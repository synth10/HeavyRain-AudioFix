@echo off
chcp 65001 >nul
echo Поиск компилятора Visual Studio 2022...

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    set "VSDIR=%%i"
)

if not defined VSDIR (
    echo [ОШИБКА] Visual Studio 2022 с компонентами C++ не найдена.
    pause
    exit /b 1
)

call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
echo Компиляция dinput8.dll (x64, статическая линковка /MT)...

cl /nologo /O2 /MT /EHsc /LD dinput8.cpp /Fe:dinput8.dll /link ole32.lib user32.lib

if %errorlevel% neq 0 (
    echo [ОШИБКА] Сборка не удалась.
    pause
    exit /b 1
)

del /q dinput8.obj dinput8.exp dinput8.lib 2>nul
echo [ГОТОВО!] Файл dinput8.dll собран и готов к распространению.
pause