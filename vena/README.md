# VENA

«Венозный механизм» для M-VAVE FM-1: 2-операторный FM, 32 пресета
в шести категориях, 4 проекта, 10 страниц, 16x16 шагов, арпеджиатор, FX.
Визуал — ANAL AUDIO: гранж-чёрный, кость, кровь.

![boot](../docs/screens/boot.png)

Экраны HOME и PATCH: `docs/screens/home.png`, `docs/screens/patch.png`
(рендер по координатам этого `app.c`).

## Что внутри

- **FM-голос (2 оператора)**: sine / triangle / saw / square, FM ratio,
  FM index, sub, TOK, drive (soft / hard / fuzz / fold).
- **32 пресета** по таблице роадмапа: 4 KICK, 8 BASS, 8 LEAD, 4 SCRATCH,
  4 FX/PAD, 4 KIT.
- **4 проекта**: `BAZUKI&CHIPSY`, `VENA LIVE`, `DIGI CORE`, `SCRATCH LAB`.
- **Фильтр** LP / HP / BP / clean + резонанс, ADSR, glide.
- **LFO** (rate / depth / destination).
- **FX**: chorus, echo, reverb, drive, post cutoff.
- **Секвенсор**: 16 шагов × 16 паттернов, акцент, слайд, gate, length, rate;
  запись на ходу и пошаговый ввод; PLAY — старт/стоп, долгий PLAY — panic.
- **Арпеджиатор**: UP / DOWN / UPDOWN / RANDOM, rate, octaves, tempo.
- **Страницы**: SYNTH, OSC, FILTER, ENV, MOD, FX, SEQ, ARP, PATCH, ANAL TOOL.
- Boot: пиксельный череп, `VENA 1.0`, `FREE FW * poka chto`,
  строка `44.1kHz 24bit STEREO` (честная: 44100 Гц, 24 бит).

## Ручки по страницам

- SYNTH: RATIO INDEX GRIT DECAY SUB TOK
- OSC: WAVE1 WAVE2 FM-RATIO FM-LEVEL FM-INDEX GRIT
- FILTER: CUTOFF RESO FILTER DRIVE-TYPE DRIVE-AMT
- ENV: ATTACK DECAY SUSTAIN RELEASE GLIDE CUTOFF
- MOD: LFO-RATE LFO-DEPTH LFO-DEST
- FX: CHORUS DELAY REVERB DRIVE CUTOFF
- SEQ: STEP NOTE ACCENT SLIDE PATTERN LENGTH
- ARP: TEMPO RATE OCTAVES MODE RATE-DIV GATE
- PATCH: RATIO INDEX GRIT DECAY + **K4 — следующий проект**
- ANAL TOOL: HUM BLOOD FLIES CHINA?

Значения категории и проекта: шапка показывает категорию пресета,
страница PATCH — проект.

## Сборка

```sh
.venv/bin/python tools/build.py vena --no-ble      # USB build
.venv/bin/python tools/build.py vena               # Bluetooth build (AC79 SDK)
```

Пакет: `vena/build/vena-usb.fwsc` / `vena.fwsc`.
Ставится в download mode (REC при включении) через FirmWave,
`tools/fm1_install.py` или `VENA-Flash.exe` (в корне репозитория).
Перед прошивкой — бэкап.

Хост-симулятор: `--host`, затем `vena/build/host/vena_host
vena/tests/screens.txt vena/build/shots`. Тесты: `screens`, `audio`,
`persist`, `midi`, `seq`.

## Лицензия

MPL-2.0, на fm1-base + felucca-bsp. Пресеты, движок и раскладка — оригинальный
контент FM-1 в духе ANAL AUDIO; это не порт плагинов.
