#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""VENA 1.0 launcher: check, back up, flash, restore. Windows.

Runs from the source tree (`python tools/vena_launcher.py`) and as the built
VENA-Flash.exe: in the exe the installer itself is bundled, so no Python and
no pip are needed on the user's machine.

The launcher never speaks USB itself. It calls the tested tools:
  fm1_install.py   install a .fwsc over USB-MIDI
  fm1_backup.py    full flash backup / restore
"""
import importlib
import os
import queue
import subprocess
import sys
import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

FROZEN = bool(getattr(sys, "frozen", False))
if FROZEN:
    BASE = Path(sys.executable).resolve().parent
    TOOLS = Path(getattr(sys, "_MEIPASS", BASE)) / "tools"
else:
    BASE = Path(__file__).resolve().parent.parent
    TOOLS = BASE / "tools"
sys.path.insert(0, str(TOOLS))

DEFAULT_FW = BASE / "releases" / "vena-usb-1.0.fwsc"
MANUAL = BASE / "INSTALL-RU.md"

BG = "#0a0a0a"
FG = "#e8e3d9"
DIM = "#8a8072"
BLOOD = "#ff2a1a"
ACID = "#c8ff00"


class StreamToQueue:
    """sys.stdout/sys.stderr for a windowed exe: lines go to the log pane."""

    def __init__(self, q):
        self.q = q
        self.buf = ""

    def write(self, text):
        if not isinstance(text, str):
            text = str(text)
        self.buf += text
        while "\n" in self.buf:
            line, self.buf = self.buf.split("\n", 1)
            self.q.put(("out", line + "\n"))

    def flush(self):
        if self.buf:
            self.q.put(("out", self.buf))
            self.buf = ""

    def isatty(self):
        return False


def auto_yes(_prompt=""):
    return True


class Launcher(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("VENA 1.0 — прошивка M-VAVE FM-1")
        self.configure(bg=BG)
        self.geometry("780x580")
        self.minsize(700, 500)
        self.q = queue.Queue()
        self.busy = False

        style = ttk.Style(self)
        style.theme_use("clam")
        style.configure("TFrame", background=BG)
        style.configure("TLabel", background=BG, foreground=FG, font=("Segoe UI", 10))
        style.configure("Dim.TLabel", background=BG, foreground=DIM, font=("Consolas", 9))
        style.configure("Head.TLabel", background=BG, foreground=BLOOD,
                        font=("Segoe UI Semibold", 18))
        style.configure("TButton", font=("Segoe UI", 10), padding=6)

        head = ttk.Frame(self)
        head.pack(fill="x", padx=16, pady=(14, 4))
        ttk.Label(head, text="VENA 1.0", style="Head.TLabel").pack(side="left")
        ttk.Label(head, text="  ANAL AUDIO × M-VAVE FM-1", style="Dim.TLabel").pack(side="left", pady=6)

        self.status = ttk.Label(self, text="Готов. Подключите FM-1 по USB.", style="Dim.TLabel")
        self.status.pack(fill="x", padx=18)

        grid = ttk.Frame(self)
        grid.pack(fill="x", padx=16, pady=10)
        steps = [
            ("1. Проверить окружение", self.check_env),
            ("2. Установить зависимости", self.install_deps),
            ("3. Найти FM-1", self.find_device),
            ("4. Сделать бэкап…", self.backup),
            ("5. Прошить VENA…", self.flash),
            ("6. Откатить бэкап…", self.restore),
        ]
        self.buttons = []
        for i, (text, fn) in enumerate(steps):
            b = ttk.Button(grid, text=text, command=fn)
            b.grid(row=i // 3, column=i % 3, sticky="ew", padx=4, pady=4)
            self.buttons.append(b)
        for c in range(3):
            grid.columnconfigure(c, weight=1)
        ttk.Button(self, text="Открыть инструкцию", command=self.open_manual).pack(pady=(2, 8))

        self.log = tk.Text(self, bg="#111", fg=FG, insertbackground=FG, relief="flat",
                           font=("Consolas", 9), wrap="word", height=14)
        self.log.pack(fill="both", expand=True, padx=16, pady=(0, 14))
        self.log.tag_configure("cmd", foreground=ACID)
        self.log.tag_configure("err", foreground=BLOOD)
        self.say("Лаунчер не трогает USB сам: он вызывает fm1_install.py и "
                 "fm1_backup.py — те же инструменты, что и FirmWave.\n")

        self.after(200, self.drain)
        self.protocol("WM_DELETE_WINDOW", self.close)

    # ---------------------------------------------------------------- helpers
    def say(self, text, tag=None):
        self.log.insert("end", text + ("\n" if not text.endswith("\n") else ""), tag)
        self.log.see("end")

    def set_busy(self, busy):
        self.busy = busy
        for b in self.buttons:
            b.configure(state="disabled" if busy else "normal")

    def run(self, title, module, argv, cmd_text=None):
        if self.busy:
            return
        self.set_busy(True)
        self.status.configure(text=title + "…")
        self.say("\n$ " + (cmd_text or f"{module} {' '.join(argv)}"), "cmd")

        def work():
            try:
                if FROZEN:
                    mod = importlib.import_module(module)
                    stream = StreamToQueue(self.q)
                    old_out, old_err = sys.stdout, sys.stderr
                    sys.stdout = sys.stderr = stream
                    try:
                        code = mod.main(list(argv), out=stream, ask=auto_yes)
                    finally:
                        stream.flush()
                        sys.stdout, sys.stderr = old_out, old_err
                else:
                    script = TOOLS / (module + ".py")
                    p = subprocess.Popen([sys.executable, "-u", str(script), *argv], cwd=str(BASE),
                                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                                         encoding="utf-8", errors="replace", bufsize=1)
                    for line in p.stdout:
                        self.q.put(("out", line))
                    code = p.wait()
                self.q.put(("done", code))
            except Exception as e:                      # noqa: BLE001 - shown to the user
                self.q.put(("out", f"ошибка запуска: {e}\n"))
                self.q.put(("done", 1))

        threading.Thread(target=work, daemon=True).start()

    def drain(self):
        try:
            while True:
                kind, value = self.q.get_nowait()
                if kind == "out":
                    bad = ("[!]" in value) or ("error" in value.lower())
                    self.say(value.rstrip("\n"), "err" if bad else None)
                elif kind == "done":
                    self.set_busy(False)
                    self.status.configure(text=f"Готово (код {value})." if value == 0
                                          else f"Не вышло (код {value}) — см. лог и INSTALL-RU.md.")
                    if value:
                        self.say(f"— процесс завершился с кодом {value}", "err")
        except queue.Empty:
            pass
        self.after(200, self.drain)

    # ----------------------------------------------------------------- actions
    def check_env(self):
        self.log.delete("1.0", "end")
        self.say(f"Сборка: {'VENA-Flash.exe' if FROZEN else 'из исходников'}  "
                 f"({Path(sys.executable).name})")
        self.say(f"Папка: {BASE}")
        ok = True
        for name in ("mido", "rtmidi"):
            try:
                mod = importlib.import_module(name)
                self.say(f"{name}: {getattr(mod, '__version__', 'есть')}")
            except ImportError:
                ok = False
                self.say(f"{name}: НЕ найден" + ("" if FROZEN else " — шаг 2"), "err")
        for name in ("fm1_install", "fm1_backup"):
            try:
                importlib.import_module(name)
                self.say(f"{name}: есть")
            except ImportError as e:
                ok = False
                self.say(f"{name}: {e}", "err")
        if DEFAULT_FW.exists():
            self.say(f"прошивка: {DEFAULT_FW.name} ({DEFAULT_FW.stat().st_size // 1024} КБ)")
        else:
            self.say("прошивка: releases\\vena-usb-1.0.fwsc не найден (соберите или положите файл)", "err")
        self.status.configure(text="Окружение в порядке." if ok else "Есть проблемы — см. лог.")

    def install_deps(self):
        if FROZEN:
            self.say("В сборке VENA-Flash.exe зависимости уже внутри — шаг не нужен.", None)
            return
        self.run("Ставлю mido и python-rtmidi", "pip", ["install", "--user", "mido", "python-rtmidi"],
                 cmd_text=f"{Path(sys.executable).name} -m pip install --user mido python-rtmidi")

    def find_device(self):
        self.run("Ищу FM-1", "fm1_install", ["--info"])

    def backup(self):
        path = filedialog.asksaveasfilename(
            title="Куда сохранить бэкап FM-1", defaultextension=".bin",
            initialdir=str(BASE), initialfile="fm1-backup.bin",
            filetypes=[("Образ флеша", "*.bin"), ("Все файлы", "*.*")])
        if path:
            self.run("Читаю флеш FM-1", "fm1_backup", ["backup", path])

    def flash(self):
        start = DEFAULT_FW.parent if DEFAULT_FW.parent.exists() else BASE
        path = filedialog.askopenfilename(
            title="Выберите прошивку .fwsc", initialdir=str(start),
            filetypes=[("Прошивка FM-1", "*.fwsc"), ("Все файлы", "*.*")])
        if not path:
            return
        if not messagebox.askyesno(
                "Прошиваем VENA?",
                "Перед прошивкой обязательно сделайте бэкап (шаг 4).\n\n"
                f"Пакет: {Path(path).name}\n\nПродолжить?"):
            return
        self.run("Прошиваю VENA", "fm1_install", [path, "--yes"])

    def restore(self):
        path = filedialog.askopenfilename(
            title="Выберите бэкап .bin", initialdir=str(BASE),
            filetypes=[("Образ флеша", "*.bin"), ("Все файлы", "*.*")])
        if not path:
            return
        if not messagebox.askyesno("Откатить?", f"Вернуть флеш из {Path(path).name}?\nТекущая прошивка будет заменена."):
            return
        self.run("Восстанавливаю бэкап", "fm1_backup", ["restore", path, "--yes"])

    def open_manual(self):
        if MANUAL.exists():
            os.startfile(str(MANUAL))                     # noqa: S606 - Windows shell open
        else:
            messagebox.showinfo("Инструкция", "INSTALL-RU.md не найден рядом с программой.")

    def close(self):
        if self.busy and not messagebox.askyesno("Идёт операция", "Процесс ещё работает. Закрыть?"):
            return
        self.destroy()


def selfcheck():
    """--selfcheck: a report file, an exit code; used to test the built exe."""
    lines, ok = [], True

    def add(text, bad=False):
        nonlocal ok
        ok = ok and not bad
        lines.append(text)

    add(f"frozen={FROZEN} exe={sys.executable} base={BASE}")
    for name in ("mido", "mido.backends.rtmidi", "rtmidi",
                 "fm1_install", "fm1_backup", "fm1_resources", "fm1ports"):
        try:
            mod = importlib.import_module(name)
            add(f"{name}: ok {getattr(mod, '__file__', '')}")
        except Exception as e:                          # noqa: BLE001
            add(f"{name}: FAIL {e}", True)
    try:
        import mido
        add(f"ports: in={len(mido.get_input_names())} out={len(mido.get_output_names())}")
    except Exception as e:                              # noqa: BLE001
        add(f"ports: FAIL {e}", True)
    add(f"firmware: {DEFAULT_FW} exists={DEFAULT_FW.exists()}")
    add(f"manual: {MANUAL} exists={MANUAL.exists()}")
    report = BASE / "vena-flash-check.txt"
    report.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines))
    return 0 if ok else 1


def main():
    if "--selfcheck" in sys.argv:
        raise SystemExit(selfcheck())
    if os.name != "nt":
        print("Лаунчер рассчитан на Windows. На Linux/macOS используйте tools/fm1_install.py.")
    app = Launcher()
    app.mainloop()


if __name__ == "__main__":
    main()
