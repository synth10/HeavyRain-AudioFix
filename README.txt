================================================================
  Heavy Rain Audio Fix (Stereo 2.0 + Dialogue Equalizer)
  Author: SYNTH10 | License: MIT
================================================================

[ENGLISH]

WHAT IT FIXES:
1. Forces Stereo 2.0 output — fixes missing speech and broken
   channel mapping on multi-channel USB audio interfaces
   (Focusrite, Audient, Steinberg, etc.) and 5.1/7.1 headsets.
2. Removes aggressive 3D distance attenuation on dialogues and
   aligns their volume with internal thoughts without affecting
   music or ambient sounds.

INSTALLATION:
1. Copy dinput8.dll into the game's root folder (next to HeavyRain.exe).
2. Launch the game — the fix works automatically.
   No extra software or libraries required.

IN-GAME CONTROLS:
- F10 — increase dialogue volume (+0.25, max 10.00)
- F9  — decrease dialogue volume (-0.25, min 5.00)
- F8  — toggle fix ON / OFF (for comparison)

CONFIGURATION:
On first launch, hr_audio_fix.ini is created automatically.
Changes via F8/F9/F10 are saved immediately.

- MonoBoost=6.00   (3D dialogue volume: 5.00 to 10.00)
- Enabled=1        (1 = on, 0 = off)
- BeepFeedback=1   (1 = beep on hotkey, 0 = silent)

UNINSTALLATION:
Delete dinput8.dll and hr_audio_fix.ini from the game folder.

----------------------------------------------------------------

[РУССКИЙ]

ЧТО ИСПРАВЛЯЕТ:
1. Принудительно переводит звук игры в Stereo 2.0 — устраняет
   пропадание речи и кривое распределение каналов на USB-аудиокартах
   (Focusrite, Audient, Steinberg и др.) и 5.1/7.1 гарнитурах.
2. Убирает агрессивное 3D-затухание диалогов и выравнивает их
   громкость с внутренними мыслями персонажа, не затрагивая музыку
   и звуки окружения.

УСТАНОВКА:
1. Скопируйте файл dinput8.dll в корневую папку с игрой
   (туда, где лежит HeavyRain.exe).
2. Запустите игру — фикс заработает автоматически.
   Никаких дополнительных программ и библиотек устанавливать не нужно.

УПРАВЛЕНИЕ В ИГРЕ:
- F10 — увеличить громкость диалогов (+0.25, максимум 10.00)
- F9  — уменьшить громкость диалогов (-0.25, минимум 5.00)
- F8  — временно выключить / включить фикс (для сравнения)

СОХРАНЕНИЕ НАСТРОЕК:
При первом запуске рядом с игрой автоматически создаётся файл
hr_audio_fix.ini. Все изменения через F8/F9/F10 сохраняются в него
мгновенно и применяются при следующих запусках игры.

- MonoBoost=6.00   (громкость 3D-диалогов: от 5.00 до 10.00)
- Enabled=1        (1 = вкл, 0 = выкл)
- BeepFeedback=1   (1 = звук при нажатии клавиш, 0 = тихо)

УДАЛЕНИЕ:
Просто удалите файлы dinput8.dll и hr_audio_fix.ini из папки с игрой.
