#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <queue>
#include <utility>
#include <atomic>
#include <mutex>

// ================= НАСТРОЙКИ =================
static const float MIN_BOOST     = 5.0f;
static const float MAX_BOOST     = 10.0f;
static const float DEFAULT_BOOST = 6.0f;
static const float BOOST_STEP    = 0.25f;

static std::atomic<float> g_MonoBoost(DEFAULT_BOOST);
static std::atomic<bool>  g_FixEnabled(true);
static std::atomic<bool>  g_BeepEnabled(true);
static std::atomic<bool>  g_StopThread(false);

static std::atomic<void*> g_DialogueBus(nullptr);
static char g_IniPath[MAX_PATH] = { 0 };

static std::mutex g_IniMtx;
static std::mutex g_GraphMtx;
static std::unordered_map<void*, std::vector<void*>> g_Parents;
static HANDLE g_HotkeyThread = nullptr;

// Структура XAUDIO2_VOICE_SENDS в XAudio 2.7 (упаковка 1 байт)
#pragma pack(push, 1)
struct XAUDIO2_VOICE_SENDS_27 {
    UINT32 OutputCount;
    void** pOutputVoices;
};
#pragma pack(pop)

using SetOutputVoices_t = HRESULT(STDMETHODCALLTYPE*)(void* This, const void* pSendList);
using SetVolume_t       = HRESULT(STDMETHODCALLTYPE*)(void* This, float Volume, UINT32 OpSet);
using SetOutputMatrix_t = HRESULT(STDMETHODCALLTYPE*)(void* This, void* pDestVoice, UINT32 SrcCh, UINT32 DstCh, const float* pLevelMatrix, UINT32 OpSet);
using DestroyVoice_t    = void(STDMETHODCALLTYPE*)(void* This);

static SetOutputVoices_t g_OrigSubSetOutputVoices = nullptr;
static SetVolume_t       g_OrigSubSetVolume       = nullptr;
static SetOutputMatrix_t g_OrigSubSetOutputMatrix = nullptr;
static DestroyVoice_t    g_OrigSubDestroyVoice    = nullptr;

// ================= СОХРАНЕНИЕ И ЗАГРУЗКА INI =================
static void InitIniPath(HMODULE hModule) {
    char modPath[MAX_PATH] = { 0 };
    if (GetModuleFileNameA(hModule, modPath, MAX_PATH) > 0) {
        char* lastSlash = strrchr(modPath, '\\');
        if (lastSlash) {
            *(lastSlash + 1) = '\0';
            strcpy_s(g_IniPath, modPath);
            strcat_s(g_IniPath, "hr_audio_fix.ini");
            return;
        }
    }
    strcpy_s(g_IniPath, "hr_audio_fix.ini");
}

static void SaveConfig() {
    std::lock_guard<std::mutex> lock(g_IniMtx);
    FILE* f = nullptr;
    if (fopen_s(&f, g_IniPath, "w") == 0 && f) {
        fprintf(f, "[AudioFix]\n");
        fprintf(f, "; Громкость 3D-диалогов (от 5.00 до 10.00, по умолчанию 6.00)\n");
        fprintf(f, "MonoBoost=%.2f\n", g_MonoBoost.load());
        fprintf(f, "; Включен ли фикс (1 = да, 0 = нет)\n");
        fprintf(f, "Enabled=%d\n", g_FixEnabled.load() ? 1 : 0);
        fprintf(f, "; Звуковой сигнал при нажатии F8/F9/F10 (1 = да, 0 = нет)\n");
        fprintf(f, "BeepFeedback=%d\n", g_BeepEnabled.load() ? 1 : 0);
        fclose(f);
    }
}

static void LoadConfig() {
    DWORD attr = GetFileAttributesA(g_IniPath);
    if (attr == INVALID_FILE_ATTRIBUTES) {
        SaveConfig();
        return;
    }

    char buf[64] = { 0 };
    GetPrivateProfileStringA("AudioFix", "MonoBoost", "6.00", buf, sizeof(buf), g_IniPath);
    float val = (float)atof(buf);
    if (val < MIN_BOOST) val = MIN_BOOST;
    if (val > MAX_BOOST) val = MAX_BOOST;
    g_MonoBoost.store(val);

    int enabled = GetPrivateProfileIntA("AudioFix", "Enabled", 1, g_IniPath);
    g_FixEnabled.store(enabled != 0);

    int beep = GetPrivateProfileIntA("AudioFix", "BeepFeedback", 1, g_IniPath);
    g_BeepEnabled.store(beep != 0);
}

// ================= ГРАФ АУДИОШИН =================
static void RecordSends(void* child, const void* pSendList) {
    if (!child) return;
    std::lock_guard<std::mutex> lock(g_GraphMtx);
    auto& vec = g_Parents[child];
    vec.clear();
    if (!pSendList) return;

    auto sends = (const XAUDIO2_VOICE_SENDS_27*)pSendList;
    if (sends->OutputCount > 0 && sends->OutputCount <= 16 && sends->pOutputVoices) {
        for (UINT32 i = 0; i < sends->OutputCount; ++i) {
            if (sends->pOutputVoices[i]) {
                vec.push_back(sends->pOutputVoices[i]);
            }
        }
    }
}

static void RecordEdge(void* child, void* parent) {
    if (!child || !parent) return;
    std::lock_guard<std::mutex> lock(g_GraphMtx);
    auto& vec = g_Parents[child];
    for (void* p : vec) {
        if (p == parent) return;
    }
    vec.push_back(parent);
}

static void RemoveVoiceFromGraph(void* voice) {
    if (!voice) return;
    std::lock_guard<std::mutex> lock(g_GraphMtx);
    g_Parents.erase(voice);
}

static bool FeedsIntoDialogueBus(void* voice) {
    void* target = g_DialogueBus.load();
    if (!voice || !target) return false;
    if (voice == target) return true;

    std::lock_guard<std::mutex> lock(g_GraphMtx);
    std::queue<std::pair<void*, int>> q;
    std::unordered_set<void*> visited;
    q.push(std::make_pair(voice, 0));
    visited.insert(voice);

    while (!q.empty()) {
        void* cur = q.front().first;
        int depth = q.front().second;
        q.pop();
        if (depth >= 6) continue;

        auto it = g_Parents.find(cur);
        if (it == g_Parents.end()) continue;

        for (void* parent : it->second) {
            if (parent == target) return true;
            if (visited.find(parent) == visited.end()) {
                visited.insert(parent);
                q.push(std::make_pair(parent, depth + 1));
            }
        }
    }
    return false;
}

// ================= ГОРЯЧИЕ КЛАВИШИ =================
static DWORD WINAPI HotkeyThreadProc(LPVOID) {
    bool prevF8 = false, prevF9 = false, prevF10 = false;

    while (!g_StopThread.load()) {
        bool f8  = (GetAsyncKeyState(VK_F8)  & 0x8000) != 0;
        bool f9  = (GetAsyncKeyState(VK_F9)  & 0x8000) != 0;
        bool f10 = (GetAsyncKeyState(VK_F10) & 0x8000) != 0;

        if (f8 && !prevF8) {
            bool st = !g_FixEnabled.load();
            g_FixEnabled.store(st);
            SaveConfig();
            if (g_BeepEnabled.load()) Beep(st ? 900 : 400, 70);
        }
        if (f9 && !prevF9) {
            float cur = g_MonoBoost.load() - BOOST_STEP;
            if (cur < MIN_BOOST) cur = MIN_BOOST;
            g_MonoBoost.store(cur);
            SaveConfig();
            if (g_BeepEnabled.load()) Beep(550, 50);
        }
        if (f10 && !prevF10) {
            float cur = g_MonoBoost.load() + BOOST_STEP;
            if (cur > MAX_BOOST) cur = MAX_BOOST;
            g_MonoBoost.store(cur);
            SaveConfig();
            if (g_BeepEnabled.load()) Beep(1100, 50);
        }

        prevF8 = f8; prevF9 = f9; prevF10 = f10;
        Sleep(30);
    }
    return 0;
}

// ================= ПРОКСИ ДЛЯ DINPUT8.DLL =================
static HMODULE g_RealDInput8 = nullptr;
using DirectInput8Create_t = HRESULT(WINAPI*)(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
static DirectInput8Create_t g_RealDirectInput8Create = nullptr;

static void LoadRealDInput8() {
    if (g_RealDInput8) return;
    char sysDir[MAX_PATH];
    GetSystemDirectoryA(sysDir, MAX_PATH);
    strcat_s(sysDir, "\\dinput8.dll");
    g_RealDInput8 = LoadLibraryA(sysDir);
    if (g_RealDInput8) {
        g_RealDirectInput8Create = (DirectInput8Create_t)GetProcAddress(g_RealDInput8, "DirectInput8Create");
    }
}

extern "C" __declspec(dllexport) HRESULT WINAPI DirectInput8Create(HINSTANCE hinst, DWORD dwVersion, REFIID riidltf, LPVOID* ppvOut, LPUNKNOWN punkOuter) {
    LoadRealDInput8();
    if (g_RealDirectInput8Create) {
        return g_RealDirectInput8Create(hinst, dwVersion, riidltf, ppvOut, punkOuter);
    }
    return E_FAIL;
}

// ================= ХУКИ XAUDIO 2.7 =================
static const GUID CLSID_XAudio2_7 = { 0x5a508685, 0xa254, 0x4fba, { 0x9b, 0x82, 0x9a, 0x24, 0xb0, 0x03, 0x06, 0xaf } };

static HRESULT STDMETHODCALLTYPE Hooked_SubSetOutputVoices(void* This, const void* pSendList) {
    RecordSends(This, pSendList);
    return g_OrigSubSetOutputVoices(This, pSendList);
}

static HRESULT STDMETHODCALLTYPE Hooked_SubSetVolume(void* This, float Volume, UINT32 OpSet) {
    if (g_FixEnabled.load() && This != g_DialogueBus.load() && Volume >= 0.05f && Volume < 1.0f) {
        if (FeedsIntoDialogueBus(This)) {
            return g_OrigSubSetVolume(This, 1.0f, OpSet);
        }
    }
    return g_OrigSubSetVolume(This, Volume, OpSet);
}

static HRESULT STDMETHODCALLTYPE Hooked_SubSetOutputMatrix(
    void* This, void* pDestVoice, UINT32 SrcCh, UINT32 DstCh, const float* pLevelMatrix, UINT32 OpSet)
{
    if (pDestVoice) {
        RecordEdge(This, pDestVoice);
    }

    if (g_FixEnabled.load() && pLevelMatrix && SrcCh == 1 && DstCh >= 2 && DstCh <= 8) {
        if (FeedsIntoDialogueBus(This) || (pDestVoice && FeedsIntoDialogueBus(pDestVoice))) {
            float maxVal = 0.0f;
            for (UINT32 i = 0; i < DstCh; ++i) {
                if (fabsf(pLevelMatrix[i]) > maxVal) maxVal = fabsf(pLevelMatrix[i]);
            }
            if (maxVal >= 0.01f) {
                float boost = g_MonoBoost.load();
                float flat[8] = { 0 };
                flat[0] = boost;
                flat[1] = boost;
                return g_OrigSubSetOutputMatrix(This, pDestVoice, SrcCh, DstCh, flat, OpSet);
            }
        }
    }

    return g_OrigSubSetOutputMatrix(This, pDestVoice, SrcCh, DstCh, pLevelMatrix, OpSet);
}

static void STDMETHODCALLTYPE Hooked_SubDestroyVoice(void* This) {
    RemoveVoiceFromGraph(This);
    if (This == g_DialogueBus.load()) {
        g_DialogueBus.store(nullptr);
    }
    g_OrigSubDestroyVoice(This);
}

static void PatchVTable(void* obj, size_t index, void* hookFunc, void** origFunc) {
    if (!obj) return;
    void** vtable = *(void***)obj;
    if (vtable[index] == hookFunc) return;

    DWORD oldProt = 0;
    if (VirtualProtect(&vtable[index], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProt)) {
        if (*origFunc == nullptr) *origFunc = vtable[index];
        vtable[index] = hookFunc;
        VirtualProtect(&vtable[index], sizeof(void*), oldProt, &oldProt);
    }
}

using CreateSubmixVoice_t = HRESULT(STDMETHODCALLTYPE*)(
    void* This, void** ppSubmixVoice, UINT32 InputChannels, UINT32 InputSampleRate,
    UINT32 Flags, UINT32 ProcessingStage, const void* pSendList, const void* pEffectChain);
static CreateSubmixVoice_t g_OrigCreateSubmixVoice = nullptr;
static bool g_HookedSub = false;

static HRESULT STDMETHODCALLTYPE Hooked_CreateSubmixVoice(
    void* This, void** ppSubmixVoice, UINT32 InputChannels, UINT32 InputSampleRate,
    UINT32 Flags, UINT32 ProcessingStage, const void* pSendList, const void* pEffectChain)
{
    HRESULT hr = g_OrigCreateSubmixVoice(This, ppSubmixVoice, InputChannels, InputSampleRate, Flags, ProcessingStage, pSendList, pEffectChain);
    if (SUCCEEDED(hr) && ppSubmixVoice && *ppSubmixVoice) {
        if (!g_HookedSub) {
            PatchVTable(*ppSubmixVoice, 1,  (void*)Hooked_SubSetOutputVoices, (void**)&g_OrigSubSetOutputVoices);
            PatchVTable(*ppSubmixVoice, 12, (void*)Hooked_SubSetVolume,       (void**)&g_OrigSubSetVolume);
            PatchVTable(*ppSubmixVoice, 16, (void*)Hooked_SubSetOutputMatrix, (void**)&g_OrigSubSetOutputMatrix);
            PatchVTable(*ppSubmixVoice, 18, (void*)Hooked_SubDestroyVoice,    (void**)&g_OrigSubDestroyVoice);
            g_HookedSub = true;
        }

        RecordSends(*ppSubmixVoice, pSendList);

        if (InputChannels == 8 && ProcessingStage == 8 && g_DialogueBus.load() == nullptr) {
            g_DialogueBus.store(*ppSubmixVoice);
        }
    }
    return hr;
}

using CreateMasteringVoice_t = HRESULT(STDMETHODCALLTYPE*)(
    void* This, void** ppMasteringVoice, UINT32 InputChannels, UINT32 InputSampleRate,
    UINT32 Flags, UINT32 DeviceIndex, const void* pEffectChain);
static CreateMasteringVoice_t g_OrigCreateMasteringVoice = nullptr;

static HRESULT STDMETHODCALLTYPE Hooked_CreateMasteringVoice(
    void* This, void** ppMasteringVoice, UINT32 InputChannels, UINT32 InputSampleRate,
    UINT32 Flags, UINT32 DeviceIndex, const void* pEffectChain)
{
    return g_OrigCreateMasteringVoice(This, ppMasteringVoice, 2, InputSampleRate, Flags, DeviceIndex, pEffectChain);
}

// ================= IAT-ХУК CoCreateInstance =================
using CoCreateInstance_t = HRESULT(WINAPI*)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID*);
static CoCreateInstance_t g_OrigCoCreateInstance = nullptr;

static HRESULT WINAPI Hooked_CoCreateInstance(REFCLSID rclsid, LPUNKNOWN pUnkOuter, DWORD dwClsContext, REFIID riid, LPVOID* ppv) {
    HRESULT hr = g_OrigCoCreateInstance(rclsid, pUnkOuter, dwClsContext, riid, ppv);
    if (SUCCEEDED(hr) && ppv && *ppv && IsEqualGUID(rclsid, CLSID_XAudio2_7)) {
        g_DialogueBus.store(nullptr);
        {
            std::lock_guard<std::mutex> lock(g_GraphMtx);
            g_Parents.clear();
        }
        PatchVTable(*ppv, 9,  (void*)Hooked_CreateSubmixVoice,    (void**)&g_OrigCreateSubmixVoice);
        PatchVTable(*ppv, 10, (void*)Hooked_CreateMasteringVoice, (void**)&g_OrigCreateMasteringVoice);
    }
    return hr;
}

static bool HookIAT(const char* dllName, const char* funcName, void* hookFunc, void** origFunc) {
    HMODULE hMod = GetModuleHandleA(nullptr);
    if (!hMod) return false;

    auto base = (BYTE*)hMod;
    auto dos = (PIMAGE_DOS_HEADER)base;
    auto nt = (PIMAGE_NT_HEADERS)(base + dos->e_lfanew);
    auto impRva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    if (!impRva) return false;

    auto imp = (PIMAGE_IMPORT_DESCRIPTOR)(base + impRva);
    for (; imp->Name; ++imp) {
        const char* modName = (const char*)(base + imp->Name);
        if (_stricmp(modName, dllName) != 0) continue;

        auto origThunk = (PIMAGE_THUNK_DATA)(base + imp->OriginalFirstThunk);
        auto thunk = (PIMAGE_THUNK_DATA)(base + imp->FirstThunk);
        for (; origThunk->u1.AddressOfData; ++origThunk, ++thunk) {
            if (IMAGE_SNAP_BY_ORDINAL(origThunk->u1.Ordinal)) continue;
            auto impByName = (PIMAGE_IMPORT_BY_NAME)(base + origThunk->u1.AddressOfData);
            if (strcmp((const char*)impByName->Name, funcName) == 0) {
                DWORD oldProt = 0;
                if (VirtualProtect(&thunk->u1.Function, sizeof(void*), PAGE_READWRITE, &oldProt)) {
                    *origFunc = (void*)thunk->u1.Function;
                    thunk->u1.Function = (ULONG_PTR)hookFunc;
                    VirtualProtect(&thunk->u1.Function, sizeof(void*), oldProt, &oldProt);
                    return true;
                }
            }
        }
    }
    return false;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        InitIniPath(hModule);
        LoadConfig();
        HookIAT("ole32.dll", "CoCreateInstance", (void*)Hooked_CoCreateInstance, (void**)&g_OrigCoCreateInstance);
        g_HotkeyThread = CreateThread(nullptr, 0, HotkeyThreadProc, nullptr, 0, nullptr);
    } else if (reason == DLL_PROCESS_DETACH) {
        g_StopThread.store(true);
        if (g_HotkeyThread) {
            WaitForSingleObject(g_HotkeyThread, 200);
            CloseHandle(g_HotkeyThread);
        }
    }
    return TRUE;
}