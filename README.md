# VENA 1.0 — FM-1

Карманный «Венозный механизм» для **M-VAVE FM-1**: 2-операторный FM,
32 пресета в шести категориях (KICK / BASS / LEAD / SCRATCH / FX / KIT),
четыре проекта, 16-шаговый секвенсор, арпеджиатор, FX и экран в духе Winamp.
Визуальный стиль — ANAL AUDIO: чёрный гранж, костяной текст, кроваво-красный акцент.

Сделано по `docs/VENA-1.0-ROADMAP.md` (Phase 2 — форк на fm1-base / felucca-bsp).

![VENA 1.0: boot](docs/screens/boot.png)

| HOME | PATCH |
|---|---|
| ![home](docs/screens/home.png) | ![patch](docs/screens/patch.png) |

Это рендеры экранов по координатам и палитре `vena/app.c` (`tools/mock_screen.py`),
а не фотографии с устройства.

Дизайн-система прошивки (палитра, типографика, сетка, экраны, движение, приёмка) —
[`docs/VENA-UI-SPEC.md`](docs/VENA-UI-SPEC.md). Там же — что перенесено с
analaudio.com и как это живёт на 240×240.

## Что внутри

- **2-операторный FM**: sine / triangle / saw / square, FM ratio, FM index,
  sub, перкуссивный TOK, drive (soft / hard / fuzz / fold).
- **32 пресета** — ровно таблица из роадмапа, в ASCII-транслитерации:
  `KIK-BAZUKA`, `BAS-PLOTNENKAYA`, `LID-DIGI`, `SKRETCH-VENA`, `FX-VZRYV`,
  `KIT-SOUSNITSA` и т.д.
- **6 категорий**: KICK (4), BASS (8), LEAD (8), SCRATCH (4), FX (4), KIT (4).
  Категория видна в шапке и на странице PATCH.
- **4 проекта**: `BAZUKI&CHIPSY` (150 BPM), `VENA LIVE` (140), `DIGI CORE` (160),
  `SCRATCH LAB` (90). K4 на странице PATCH переключает проект: темп, паттерн
  и стартовый пресет.
- Фильтр LP / HP / BP / clean, ADSR, glide, LFO, FX (chorus, echo, reverb,
  drive, cutoff).
- **16 шагов × 16 паттернов**, акценты, слайды, gate, rate, запись на ходу.
- **Арпеджиатор**: up / down / up-down / random, rate, octaves, tempo.
- **10 страниц**: SYNTH, OSC, FILTER, ENV, MOD, FX, SEQ, ARP, PATCH, ANAL TOOL.
- Boot-экран: пиксельный череп, «VENA 1.0», «FREE FW * poka chto».
- HOME: осциллограф как эквалайзер и честная строка `44.1kHz 24bit STEREO`.

Все физические кнопки работают: FX, SEL, ENV, LFO, EDIT, GLO (Bluetooth), HOME,
SAVE, ARP, SEQ, PLAY, REC, OCT-, OCT+; энкодеры крутят параметры страницы;
SELECT листает пресеты; SAVE пишет настройки и паттерны во флеш.

Раскладка страниц и ручек: [README в vena/](vena/README.md).

## Установка (для пользователя)

Самый простой путь — **`VENA-Flash.exe`** в корне репозитория: двойной
щелчок, и всё. Python и pip не нужны — `mido`, `python-rtmidi`, установщик
и бэкап уже внутри (~10 МБ).

![VENA-Flash](docs/screens/home.png)

Он проверяет окружение, находит FM-1, делает бэкап, прошивает `.fwsc`
и умеет откатывать бэкап. Подробно, по шагам, с кодами ошибок:
[INSTALL-RU.md](INSTALL-RU.md).

Из исходников: `python tools/vena_launcher.py`.

Вручную:

```sh
python tools/fm1_install.py releases/vena-usb-1.0.fwsc --yes
```

Download mode: держать **REC** при включении. Перед прошивкой —
`tools/fm1_backup.py backup my-fm1.bin`.

## Сборка

```sh
.venv/bin/python tools/build.py vena --no-ble    # USB build
.venv/bin/python tools/build.py vena             # Bluetooth build
```

Сборка лаунчера и скриншотов:

```sh
python -m pip install --user mido python-rtmidi pyinstaller pillow
python tools/build_exe.py
python tools/mock_screen.py
```

Хост-симулятор (тот же код, без железа):

```sh
.venv/bin/python tools/build.py vena --host
./vena/build/host/vena_host vena/tests/screens.txt vena/build/shots
```

Тесты: `screens`, `audio`, `persist`, `seq`, `midi`.

## Лицензия и благодарности

Собрано на [fm1-base](https://github.com/charlesvestal/fm1-base) и
[felucca-bsp](https://github.com/hugelton/felucca-bsp), MPL-2.0; см.
[CREDITS.md](CREDITS.md), [DESIGN.md](DESIGN.md), [LICENSING.md](LICENSING.md).

Это не порт плагинов AnalMech / AnalTool: движок, пресеты и раскладка —
оригинальный контент FM-1 в их духе. Названия продуктов принадлежат владельцам.

## Статус (кратко)

**Сделано:** форк `mech` → VENA; палитра, boot-череп, HOME с `44.1kHz 24bit STEREO`;
32 пресета в 6 категориях; 4 проекта (K4 на PATCH); `VENA-Flash.exe` (v1.0.1,
зависимости внутри); рендеры экранов; релизы v1.0 / v1.0.1 на GitHub.

**Остановились:** `.fwsc` не собран — нет Linux-тулчейна (clang 4.0.1 + AC79 SDK);
аудио не отслушано, host-тесты не прогнаны; на GitHub только exe, не прошивка.

**Осталось:** 1) собрать `.fwsc` и прогнать тесты (`screens`, `audio`, `persist`,
`seq`, `midi`); 2) отслушать и подкрутить 32 пресета; 3) CI: сборка прошивки и
релиз автоматически; 4) страница PROJECTS и независимые банки паттернов;
5) решить базу: ANALMECH (1 голос, 16 шагов) или переезд на Felucca
(4 трека, 13 движков, 64 шага); 6) Phase 3 — DLC «Базуки&Чипсы 2».
