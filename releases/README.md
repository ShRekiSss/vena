# releases

`vena-usb-1.0.2.fwsc` — основная прошивка VENA 1.0.2 для FM-1 (USB; Bluetooth
выключен). Именно её ищет `VENA-Flash.exe` рядом с собой (папка `releases`
или файл рядом с exe). Идентичность USB: `FM-1_79010002`. В этой версии
поднят гейн всех 32 пресетов и наконец работает громкость от velocity.

SHA-256 (дублируется в `SHA256SUMS.txt`):

```
af16568f04d32144c4be2feb631d596a5cba0000ab2b65b5183cb3fbc82cf0dc  vena-usb-1.0.2.fwsc
```

`vena-usb-1.0.fwsc` — предыдущая сборка 1.0 (SHA-256
`57c193efbbe664217cb591ad32f0b34811a1ef12250dfc17141b93a681386ed5`);
пересобрана из исходников байт-в-байт. Установщик умеет и её.

`analmech-usb-0.2.fwsc` — прошлая сборка (ANALMECH, шуточная прошивка).
Это **не** VENA: не прошивайте её, ожидая экран VENA.

Пересобрать:

```sh
python tools/build.py vena --no-ble --release 1.0.2
```

Шрифты Barlow (OFL) лежат в `assets/fonts/`; без них сборка падает на
`tools/gen_font.py`. Нужен Linux-тулчейн JieLi (clang 4.0.1) и AC79 SDK —
см. `tools/get_toolchain.sh`. Перед прошивкой — бэкап (`tools/fm1_backup.py`).