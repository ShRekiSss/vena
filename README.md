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

Самый простой путь — **`VENA-1.0-windows.zip`** из релизов: внутри
`VENA-Flash.exe` и `releases\vena-usb-1.0.2.fwsc`. Распаковать целиком,
запустить exe — Python не нужен. Установщик собран из
[FirmWave](https://github.com/wellingtonsaam/firmwave-mflasher-plus) (MIT);
исходники форка — в `tools/vena_flash`.

Он находит FM-1, делает бэкап в `Документы\VENA\backups`, прошивает
`releases\vena-usb-1.0.2.fwsc` (файл уже выбран при запуске) и умеет
откатывать бэкап. Красная кнопка **INSTALL VENA** берёт этот файл сама и
открывает обзор прошивки; без бэкапа в `Документы\VENA\backups` она откажет.
Окно — светлый коллаж в духе `docs/VENA-UI-SPEC.md`: костяной фон, тёмный
текст, кислотно-жёлтый LCD с синими буквами, маджента/фиолет/кровь на
кнопках, кровяные рамки и шрифт Barlow из прошивки. Как это выглядит:
[`docs/vena-flash-window.png`](docs/vena-flash-window.png) (скриншот с
подставным FM-1, не с железа).
Подробно, по шагам, с кодами ошибок: [INSTALL-RU.md](INSTALL-RU.md).

`VENA-Flash.exe` из корня можно запускать и из репозитория: он ищет
прошивку в `releases\` рядом с собой или в текущей папке.

Вручную (download mode, без окна):

```sh
python tools/fm1_install.py releases/vena-usb-1.0.2.fwsc --yes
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
32 пресета в 6 категориях; 4 проекта (K4 на PATCH); `VENA-Flash.exe` (собран из
[FirmWave](https://github.com/wellingtonsaam/firmwave-mflasher-plus), MIT);
рендеры экранов; прошивка `releases/vena-usb-1.0.2.fwsc`.

**Проверено 13–14 декабря:** все 6 host-тестов (`screens`, `screens2`, `audio`,
`persist`, `seq`, `midi`) проходят; прошивка собирается воспроизводимо —
пересборка 1.0 совпала байт-в-байт с `releases/vena-usb-1.0.fwsc`.
1.0.2 (с новым гейном) имеет SHA-256
`af16568f04d32144c4be2feb631d596a5cba0000ab2b65b5183cb3fbc82cf0dc`,
идентичность `FM-1_79010002` — см. `releases/SHA256SUMS.txt`. Подробности
первой проверки — `docs/VENA-1.0-build-report.pdf/docx`.

**Проверено на реальном FM-1 (15 декабря, пользователь):** SAVE BACKUP
создаёт файл в `Документы\VENA\backups`; кнопка INSTALL VENA находит
`releases\vena-usb-1.0.2.fwsc`, открывает обзор и ставит прошивку; после
прошивки синт работает и кнопки отзываются. Не проверялись на железе:
RESTORE BACKUP (откат), установка m-bootloader и длинная сессия —
бэкап перед прошивкой всё равно обязателен.

**Громкость исправлена в 1.0.2:** в `vena/app.c` у каждого пресета появился
коэффициент `boost`, а в микшер наконец применён `voice_vel` (в 1.0/1.0.1
velocity не влиял на громкость). `vena/tests/audio.txt` теперь рендерит
все 32 пресета и проверяет пик (fail ниже −24 dBFS, выше −2 dBFS); все 32
пика после настройки лежат около −15 dBFS при velocity 100.

**Осталось по отчёту:** версия формата настроек и независимые банки паттернов
на проект; чистить предупреждения компилятора; потом 64 шага и параметрические
локи. Базу менять не рекомендуется (Felucca — GPL-3.0, VENA — MPL-2.0).