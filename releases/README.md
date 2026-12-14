# releases

`vena-usb-1.0.1.fwsc` — основная прошивка VENA 1.0.1 для FM-1 (USB; Bluetooth
выключен). Именно её ищет `VENA-Flash.exe` рядом с собой (папка `releases`
или файл рядом с exe). Идентичность USB: `FM-1_79010001`.

SHA-256 (дублируется в `SHA256SUMS.txt`):

```
1638ad178360be66ec882f2b940f1b7455ee295aea0e31fee4a4a632c977d6bd  vena-usb-1.0.1.fwsc
```

`vena-usb-1.0.fwsc` — предыдущая сборка 1.0 (SHA-256
`57c193efbbe664217cb591ad32f0b34811a1ef12250dfc17141b93a681386ed5`);
пересобрана из исходников байт-в-байт. Установщик умеет и её.

`analmech-usb-0.2.fwsc` — прошлая сборка (ANALMECH, шуточная прошивка).
Это **не** VENA: не прошивайте её, ожидая экран VENA.

Пересобрать:

```sh
python tools/build.py vena --no-ble --release 1.0.1
```

Шрифты Barlow (OFL) лежат в `assets/fonts/`; без них сборка падает на
`tools/gen_font.py`. Нужен Linux-тулчейн JieLi (clang 4.0.1) и AC79 SDK —
см. `tools/get_toolchain.sh`. Перед прошивкой — бэкап (`tools/fm1_backup.py`).