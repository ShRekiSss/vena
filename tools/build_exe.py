#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Build VENA-Flash.exe (Windows) from tools/vena_launcher.py.

    python -m pip install --user mido python-rtmidi pyinstaller
    python tools/build_exe.py

The result is dist/VENA-Flash.exe, copied to the repository root because the
launcher looks for releases/ and INSTALL-RU.md next to itself.
"""
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PYI = [
    sys.executable, "-m", "PyInstaller",
    "--noconfirm", "--clean", "--onefile", "--windowed",
    "--name", "VENA-Flash",
    "--icon", str(ROOT / "docs" / "vena.ico"),
    "--paths", str(ROOT / "tools"),
    "--hidden-import", "fm1_install",
    "--hidden-import", "fm1_backup",
    "--hidden-import", "fm1_resources",
    "--hidden-import", "fm1ports",
    "--hidden-import", "mido.backends.rtmidi",
    "--collect-all", "rtmidi",
    "--distpath", str(ROOT / "dist"),
    "--workpath", str(ROOT / "build" / "pyi"),
    "--specpath", str(ROOT / "build"),
    str(ROOT / "tools" / "vena_launcher.py"),
]


def main():
    subprocess.run(PYI, check=True)
    exe = ROOT / "dist" / "VENA-Flash.exe"
    if not exe.exists():
        raise SystemExit("build: no dist/VENA-Flash.exe")
    shutil.copy2(exe, ROOT / "VENA-Flash.exe")
    print(f"built {exe} ({exe.stat().st_size / 1048576:.1f} MB)")
    print(f"copied to {ROOT / 'VENA-Flash.exe'}")


if __name__ == "__main__":
    main()
