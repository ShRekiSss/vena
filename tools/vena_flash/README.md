# VENA-Flash

The Windows installer that ships as `VENA-Flash.exe` in the repository root:
back up, restore and install the VENA firmware on the M-VAVE FM-1 through the
chip's USB download mode.

It is [FirmWave 2.1](https://github.com/wellingtonsaam/firmwave-mflasher-plus)
(MIT, by Wellington Saam, based on M-Flasher by Julius Vitkauskas) with a
VENA rebrand. Upstream source and docs: `README-UPSTREAM.md`; licence: `LICENSE`.

## What this fork changes

- name, window title, About text and version resource: **VENA-Flash 2.0.0**;
- `docs/vena.ico` as the program and window icon;
- masthead: `VENA · FLASHER · FM-1`, tagline `FOR THE M-VAVE FM-1 · VENA 1.0`;
- the About dialog and the GitHub button point to this repository;
- backups and the log go to `Documents\VENA` (`vena.log`);
- the library lives in `%APPDATA%\VENA\library`;
- at start it looks for `releases\vena-usb-1.0.2.fwsc` (or the same file loose)
  next to the exe or in the current directory, and preselects it as the
  firmware to install;
- a fourth key, **INSTALL VENA** (blood-red), selects that bundled package and
  opens the write's review in one click. It still refuses to run before a
  backup in `Documents\VENA\backups` and still asks for confirmation — only file
  picking is skipped;
- the window speaks Russian (buttons, tabs, dialogs, log) and uses Oswald (OFL,
  `assets/Oswald-OFL.txt`) — a condensed pixel-ish sans with Cyrillic, in VENA's
  bright collage palette;
- the window is the bright collage of `docs/VENA-UI-SPEC.md`, kept legible:
  bone ground, black type, an acid LCD with blue letters, acid/magenta/violet
  sticker keys (the VENA one blood), blood 2 px rails, square corners, Oswald
  SemiCondensed type (the firmware's font) and the bone skull as the app mark;
- the firmware picker opens in the bundled package's folder;
- Windows DPI awareness is set at startup (the GNU build has no manifest for
  it), so the window is not blurry on scaled displays.

The flashing code and the protocol are upstream's, unchanged; the UI's colours,
fonts and corner radius are VENA's.

## Build (Windows)

Needs Rust (GNU toolchain) and MinGW-w64:

```sh
rustup toolchain install stable-x86_64-pc-windows-gnu --profile minimal
rustup default stable-x86_64-pc-windows-gnu
winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT
# put ...\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_*\mingw64\bin on PATH
cargo build --release
```

The result is `target\release\vena-flash.exe`; copy it over `VENA-Flash.exe` in
the repository root. For screenshots the app takes
`FIRMWAVE_PREVIEW=1` (or `=fm1`), `FIRMWAVE_SHOT=file.bmp` and
`FIRMWAVE_DIALOG=about`.

The MSVC toolchain builds the same source (the manifest then comes from
`build.rs` instead of the runtime call).

## State

Built and smoke-tested on 2026-12-14 (112 upstream tests pass after the rebrand): the window opens, the preview shows an
FM-1, the log finds `releases\vena-usb-1.0.2.fwsc`. **Not yet run against a real
FM-1**: back up before flashing.
