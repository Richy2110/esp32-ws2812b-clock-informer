# Инструкции для AI-агентов (AGENTS.md)

Этот файл описывает правила работы с репозиторием **esp32-ws2812b-clock-informer** (форк проекта `Clock`).

## 1. Структура проекта и хранение документации
- **Корень репозитория должен оставаться чистым.** В корне допускаются только:
  - `README.md`, `LICENSE.md`, `AGENTS.md`
  - `platformio.ini`, `400k_spiffs.csv`, `.gitignore`
  - схемы `clock_diagram.*`
  - рабочие каталоги: `src/`, `include/`, `data/`, `doc/`
- **Все справочные и документационные файлы** хранятся строго в каталоге `doc/` (например, `doc/DFPLAYER_SETUP.md`, `doc/JAAM_API_INTEGRATION.md`, `doc/JAAM_REGIONS_USAGE.md`, `doc/ALERT_TYPES_HOW_IT_WORKS.md`, `doc/binary_bits.txt`).
- **Перед внесением изменений** сначала проверь существующую документацию в `doc/` и `README.md`, а не дублируй её.
- **Не создавай в корне проекта** отчёты о проделанной работе, чеклисты, сводки компиляции, FAQ, changelog-и по каждому фиксу (`*_SUMMARY.*`, `*_STATUS.*`, `*_CHECKLIST.*`, `COMPILATION_SUCCESS.txt`, `00_READ_ME_FIRST.txt` и т.п.). Краткий итог пиши в ответе пользователю или в тексте коммита.
- Если действительно требуется новая постоянная инструкция — добавляй её в `doc/` (в формате Markdown `.md`) и обновляй ссылку в `README.md`.

## 2. Git и временные файлы
- **Никогда не добавляй в git** временные файлы, отладочные скрипты, дампы страниц, логи сборки и локальные конфиги:
  - `compile_commands.json`, `.cache/`, `.pio/`, `.vscode/`
  - `include/defines.h` (личный конфиг железа; в git хранится только шаблон `include/defines.h.sample`)
  - `data/*.json` (кроме `data/localization_*.json` и `data/clear_*.json`)
  - временные скрипты (`*.py`, `test_*.sh`, `test_*.ps1`), скачанные страницы (`page.html`), логи (`*.log`, `*_output.txt`, `*.tmp`)
- Если для отладки создавался временный скрипт или файл — удали его сразу после проверки, не оставляя в рабочей директории.

## 3. Архитектура и сборка (PlatformIO)
- Целевая платформа по умолчанию для тестирования: **`esp32c3`** (`pio run -e esp32c3`), также поддерживаются `esp32` и `esp8266`.
- В `platformio.ini` зафиксирована платформа `espressif32 @ 6.10.0` (C++11 / Arduino-ESP32 2.x) — **не снимай фиксацию версии** без полной проверки сборки.
- Основные библиотеки проекта:
  - LED-матрица: `SerhiiLe/TinyLED` (совместимый API с FastLED; не использовать `DEFINE_GRADIENT_PALETTE`, использовать `CRGBPalette16`)
  - Telegram: `SerhiiLe/asyncTelegramAPI` (неблокирующий FSM, своя очередь отправки)
  - HTTP/HTTPS-клиент: `SerhiiLe/asyncHTTP` (`httpClient` в `include/asyncHTTP_global.h`, `setKeepAlive(0)` для экономии RAM)
  - Wi-Fi портал: `SerhiiLe/WiFiSetup` (на ESP32 включён `WiFi.setSleep(false)`)
  - FTP: `SerhiiLe/FTPServer`
  - Кнопка: `SerhiiLe/Buttons`
- После любых правок кода проверяй сборку командой `pio run -e esp32c3`.
