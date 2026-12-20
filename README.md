# VENA 2.0 — FM-1

VENA 2.0 — это MONO2K, пересобранный под имя и стиль VENA. Шесть моно-машин на одной дорожке,
64 шага с параметрическими локами, триггерными условиями и рэтчетами, шина LO-FI и четыре
фабричных партитуры: **CIRCUIT**, **TIDE**, **SUSPEND**, **LANTERN**. Звук, движок, пресеты и
платформа целиком взяты из [MONO2K](https://github.com/InigoHernandez/mono2k); от VENA остались
имя, заставка, палитра (кость/гранжевый чёрный/кровь), череп и установщик.
Заставка VENA анимированная: VHS-разрыв, череп с трещинами и выбитым зубом,
marquee, мигающая кислота; внутренние страницы и все 64 шага — от MONO2K.
Окно `VENA-Flash.exe` говорит по-русски.

**Статус:** прошивка собирается и проходит host-проверку; **на реальном FM-1 2.0 ещё не
проверялась**. VENA 1.0.2, которую ты уже поставил, остаётся в `releases/` как рабочая версия.
Перед любой прошивкой — `SAVE BACKUP`.

## Что внутри

- **Machines:** GND-SIN / GND-NOIS / GND-PERC / SID-6581 / FM+STAT / FM+PAR / FM+DYN /
  SWAV-SAW / SWAV-PUL / SWAV-ENS / DIGI-WAV / VOX-6 / FX-CHORUS / FX-RINGMOD / FX-DYNAMIX и
  четыре барабанных синтезатора (DRM-KICK / SNAR / HATS / CYMB).
- **На дорожку:** SYN A–H, AMP (ADSR, DIST, VOL, PAN, PORT), FILT (HP/LP, резонанс, огибающая),
  FX (EQ, SRR, дилей в 8-bit mu-law), DSTR, три LFO на любой параметр, ARP.
- **Секвенсор:** 6 × 64 шага, ноты/акцент/слайд, длина ноты, параметрические локи, типы тригеров,
  условия (chance, A:B, 1ST, PRE, FILL), рэтчеты, своя длина и скорость на дорожку, свинг,
  живая запись, очереди паттернов, POLY (аккорды на одной дорожке).
- **Шина:** реверб на обратной связи, 4-bit ADPCM, драйв, 26 эффектов PERFORM в трёх банках.
- **MIDI:** шесть каналов, CC-карта Monomachine, синхронизация по MIDI-clock (USB и TRS),
  thru и Patch Editor через USB-SysEx.
- **Экран:** 240 × 240, 1 бит, дизеринг, пиксельный шрифт, анимированные карточки машин.
  Цвета экрана — VENA: костяные чернила по гранжевому чёрному (в `GLO > SET > SCRN` можно
  поменять на светлый вариант), заставка с кровяной шапкой и черепом. Карточки машин анимируются.
- **Хранилище:** MONO2K пишет свой проект в последние 128 КБ области данных (`0xC0000`–`0xE0000`)
  и **перезаписывает** сохранения других прошивок. Перед переходом с 1.0 сделай бэкап.

## Установка

1. Возьми **`VENA-2.0-windows.zip`**: внутри `VENA-Flash.exe`, `releases\vena-usb-2.0.fwsc` и
   `INSTALL-RU.md`, управление — [`docs/QUICKSTART-RU.md`](docs/QUICKSTART-RU.md).
2. Подключи FM-1, нажми **SAVE BACKUP** — файл уйдёт в `Документы\VENA\backups`. Скопируй его
   на флешку.
3. Переведи синт в download mode (выключи, зажми REC, включи), нажми красную **INSTALL VENA**:
   она сама выберет `vena-usb-2.0.fwsc`, покажет обзор и спросит подтверждение.
4. Не выдёргивай кабель до `Done`. Откат — **RESTORE BACKUP** и файл из `Документы\VENA\backups`.

`INSTALL VENA` не работает без бэкапа на диске и не обходит обзор/подтверждение. Подробно —
[INSTALL-RU.md](INSTALL-RU.md).

## Проверено / не проверено

- Host: `build/host/m2k_host` рендерит A01–A04 (пики −0.8 / −0.0 / −1.8 dBFS), обходит все
  страницы и сообщает «every text clear».
- Прошивка: `python tools/fm1/build.py --release 2.0` проходит все проверки сборщика
  (размер образа 581556 из 581564 байт, RAM 96896 из 98304, pool 334580 из 344064).
- Полный список и руки MONO2K — [docs/mono2k/HANDBOOK.md](docs/mono2k/HANDBOOK.md).
- **Не проверено:** заставка и работа 2.0 на FM-1, прошивка через INSTALL VENA, откат.

## Сборка

WSL/Linux (`JIELI_TOOLCHAIN` — JieLi clang 4.0.1 для pi32v2, `AC79_SDK` — AC79NN SDK;
их ставит `tools/setup_toolchain.sh`):

```sh
cd vena-app
export JIELI_TOOLCHAIN=/path/to/jieli-linux-toolchains-20260730.1
export AC79_SDK=/path/to/fw-AC79_AIoT_SDK
export JIELI_DOCKER=0
python3 tools/fm1/build.py --release 2.0     # build/fm1/vena-usb-2.0.fwsc
cc -O2 -Ifirmware/src -Ifirmware/gen -o build/host/m2k_host host/m2k_host.c -lm
build/host/m2k_host build/host
```

## История и лицензии

VENA 1.0 / 1.0.2 (2-операторный FM, 32 пресета, 4 проекта) осталась в истории репозитория и в
релизе `v1.0.2`; её исходники — `vena/`, `device/`, `tools/build.py` (MPL-2.0). VENA 2.0
собрана из MONO2K (GPL-3.0-only, Sequencist; платформа Felucca / CS-1 / SLOOP / Dinghy — см.
`firmware/fm1/README.md`), текст лицензии — `LICENSE-MONO2K-GPL-3.0.txt`. Установщик — MIT-форк
FirmWave с сохранённой атрибуцией (`tools/vena_flash`). Подробности — [LICENSING.md](LICENSING.md)
и [CREDITS.md](CREDITS.md).
