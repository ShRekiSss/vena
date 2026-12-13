# releases

`vena-usb-1.0.fwsc` — прошивка VENA 1.0 для FM-1 (USB; Bluetooth в этой сборке
выключен). Это тот файл, который ищет `VENA-Flash.exe` рядом с собой.

`analmech-usb-0.2.fwsc` — прошлая сборка (ANALMECH, шуточная прошивка).
Это **не** VENA: не прошивайте её, ожидая экран VENA.

Пересобрать VENA:

```sh
python tools/build.py vena --no-ble
```

Шрифты Barlow (OFL) лежат в `assets/fonts/`; без них сборка падает на
`tools/gen_font.py`. Нужен Linux-тулчейн JieLi (clang 4.0.1) и AC79 SDK —
см. `tools/get_toolchain.sh`. Перед прошивкой — бэкап (`tools/fm1_backup.py`).
