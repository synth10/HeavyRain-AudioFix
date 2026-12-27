# Heavy Rain Audio Fix

**Language / Язык:** [English](#english) | [Русский](#русский)

---

<a name="english"></a>
## English

An open-source `dinput8.dll` audio fix for the PC version of **Heavy Rain**.

### What It Fixes
* **Force Stereo 2.0:** Fixes missing dialogue and broken channel mapping on multi-channel USB audio interfaces (Focusrite, Audient, Steinberg, etc.) and 5.1/7.1 headsets.
* **Balanced 3D Dialogues:** Removes aggressive 3D distance attenuation on character speech and aligns dialogue volume with internal thoughts, leaving music and ambient sounds untouched.
* **Zero Dependencies:** Statically compiled (`/MT`) — no need to install Visual Studio or extra Visual C++ Redistributable packages.

### Installation
1. Download the latest `HeavyRain_AudioFix.zip` from the [Releases](../../releases) page.
2. Extract `dinput8.dll` into the game's root folder (next to `HeavyRain.exe`).
3. Launch the game — the fix works automatically.

### In-Game Controls
* **`F10`** — Increase dialogue volume (`+0.25`, max `10.00`)
* **`F9`** — Decrease dialogue volume (`-0.25`, min `5.00`)
* **`F8`** — Toggle fix ON / OFF (for quick comparison)

### Configuration (`hr_audio_fix.ini`)
On first launch, `hr_audio_fix.ini` is automatically created next to the game executable. Any changes made via `F8`/`F9`/`F10` are saved immediately and persist across restarts.

```ini
[AudioFix]
MonoBoost=6.00    ; 3D dialogue volume level (5.00 to 10.00, default 6.00)
Enabled=1         ; Enable fix (1 = yes, 0 = no)
BeepFeedback=1    ; Audio beep on F8/F9/F10 press (0 = disable)
```

### Uninstallation
Simply delete `dinput8.dll` and `hr_audio_fix.ini` from the game folder.

### Security & Antivirus Notice
This project is 100% open-source, and release binaries are compiled automatically via GitHub Actions directly from `dinput8.cpp`. Because the DLL hooks XAudio 2.7 in memory and listens for hotkeys (`F8`–`F10`), some antivirus engines may occasionally flag it as a false positive. You can inspect the source code or compile it yourself using `build.bat`.

### Author & Links
Created by **SYNTH10**.

**🎁 Support the Author (Voluntary Donations):**
* [DonationAlerts](https://www.donationalerts.com/r/synth10)
* [Boosty](https://boosty.to/synth10)
* [Yandex Tips](https://tips.yandex.ru/guest/payment/9006480)
* [Suggest a Game (VK)](https://vk.com/topic-224390507_55315736)

**⚔️ Gaming Channels:**
* [YouTube](https://www.youtube.com/@SYNTH10GAMES)
* [Twitch](https://www.twitch.tv/synth10_games)
* [VK Community](https://vk.com/synth10games)
* [VK Video Live](https://live.vkvideo.ru/synth10games)

**🎹 Music & Socials:**
* [Telegram](https://t.me/synth10)
* [VK](https://vk.com/synth10prod)
* [Dzen](https://dzen.ru/synth10)

**🎵 Listen to SYNTH10:**
* [Spotify](https://open.spotify.com/artist/7gY0k0sGai4IVpS6voAuD8)
* [YouTube Music](https://music.youtube.com/channel/UCuA9Y1-5q7priITQruyg2oA)
* [Apple Music (1)](https://music.apple.com/us/artist/synth10/1597580738)
* [Apple Music (2)](https://music.apple.com/us/artist/synth10/1596718784)
* [Yandex Music](https://music.yandex.ru/artist/13863233)
* [VK Music](https://vk.com/artist/synth10)
* [Zvuk](https://zvuk.com/artist/211390609)
* [MTS Music (KION)](https://music.mts.ru/artist/13863233)

### License & Disclaimer
Distributed under the [MIT License](LICENSE). This software is provided "as is", without warranty of any kind.
This is an unofficial, fan-made open-source fix and is not affiliated with, endorsed by, or connected to Quantic Dream or Sony Interactive Entertainment. All trademarks belong to their respective owners. This repository contains no game files or copyrighted assets.

---

<a name="русский"></a>
## Русский

Открытый аудио-фикс (`dinput8.dll`) для ПК-версии **Heavy Rain**.

### Что исправляет
* **Принудительный Stereo 2.0:** устраняет пропадание речи и кривое распределение каналов на многоканальных USB-аудиокартах (Focusrite, Audient, Steinberg и др.) и 5.1/7.1 гарнитурах.
* **Выравнивание 3D-диалогов:** убирает агрессивное 3D-затухание речи персонажей и выравнивает громкость диалогов под уровень внутренних мыслей, не затрагивая музыку и звуки окружения.
* **Работает из коробки:** собран со статической линковкой (`/MT`) — не требует установки Visual Studio или дополнительных библиотек Visual C++.

### Установка
1. Скачайте последний архив `HeavyRain_AudioFix.zip` из раздела [Releases](../../releases).
2. Скопируйте файл `dinput8.dll` в корневую папку игры (туда, где лежит `HeavyRain.exe`).
3. Запустите игру — фикс заработает автоматически.

### Управление в игре
* **`F10`** — увеличить громкость диалогов (`+0.25`, максимум `10.00`)
* **`F9`** — уменьшить громкость диалогов (`-0.25`, минимум `5.00`)
* **`F8`** — временно выключить / включить фикс (для сравнения)

### Настройки (`hr_audio_fix.ini`)
При первом запуске рядом с игрой автоматически создаётся файл `hr_audio_fix.ini`. Все изменения через `F8`/`F9`/`F10` сохраняются в него мгновенно и применяются при следующих запусках.

```ini
[AudioFix]
MonoBoost=6.00    ; Громкость 3D-диалогов (от 5.00 до 10.00, по умолчанию 6.00)
Enabled=1         ; Включён ли фикс (1 = да, 0 = нет)
BeepFeedback=1    ; Звуковой сигнал при нажатии F8/F9/F10 (0 = отключить)
```

### Удаление
Просто удалите файлы `dinput8.dll` и `hr_audio_fix.ini` из папки с игрой.

### Безопасность и антивирусы
Исходный код полностью открыт, а релизная версия собирается автоматически серверами GitHub Actions напрямую из `dinput8.cpp`. Поскольку DLL перехватывает вызовы XAudio 2.7 в памяти и отслеживает нажатия `F8`–`F10`, некоторые антивирусы могут выдавать ложное срабатывание. Вы всегда можете проверить код вручную или собрать DLL самостоятельно через `build.bat`.

### Автор и ссылки
Автор: **SYNTH10**.

**🎁 Поддержать автора и канал:**
* [Яндекс Чаевые](https://tips.yandex.ru/guest/payment/9006480)
* [DonationAlerts](https://www.donationalerts.com/r/synth10)
* [Boosty](https://boosty.to/synth10)
* [Предложить игру (ВК)](https://vk.com/topic-224390507_55315736)

**⚔️ Игры (читай и смотри SYNTH10):**
* [ВК (сообщество)](https://vk.com/synth10games)
* [ВК Видео Лайв](https://live.vkvideo.ru/synth10games)
* [YouTube](https://www.youtube.com/@SYNTH10GAMES)
* [Twitch](https://www.twitch.tv/synth10_games)

**🎹 О моей музыке:**
* [Telegram](https://t.me/synth10)
* [VK](https://vk.com/synth10prod)
* [Дзен](https://dzen.ru/synth10)

**🎵 Слушай SYNTH10:**
* [Яндекс Музыка](https://music.yandex.ru/artist/13863233)
* [ВК Музыка](https://vk.com/artist/synth10)
* [Сбер ЗВУК](https://zvuk.com/artist/211390609)
* [КИОН (МТС Музыка)](https://music.mts.ru/artist/13863233)
* [Spotify](https://open.spotify.com/artist/7gY0k0sGai4IVpS6voAuD8)
* [Apple Music 1](https://music.apple.com/us/artist/synth10/1597580738)
* [Apple Music 2](https://music.apple.com/us/artist/synth10/1596718784)
* [YouTube Music](https://music.youtube.com/channel/UCuA9Y1-5q7priITQruyg2oA)

### Лицензия и отказ от ответственности
Распространяется под лицензией [MIT License](LICENSE). Программное обеспечение предоставляется «как есть» («AS IS»), без каких-либо гарантий. Автор не несёт ответственности за любые возможные последствия использования.
Это неофициальный фанатский фикс с открытым исходным кодом, не связанный с Quantic Dream или Sony Interactive Entertainment. Все торговые марки принадлежат их правообладателям. Репозиторий не содержит файлов игры.
