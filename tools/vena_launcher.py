#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""VENA 1.0 launcher for Windows: check, back up, flash, restore.

A thin, friendly front end for the tools that already do the work:
  tools/fm1_install.py   install a .fwsc over USB-MIDI
  tools/fm1_backup.py    full flash backup / restore

It never speaks USB itself, so it cannot drift from the tested installer.
Run it from the repository root:

    python tools/vena_launcher.py
"""
import os
import queue
import subprocess
import sys
import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

ROOT = Path(__file__).resolve().parent.parent
INSTALL = ROOT / "tools" / "fm1_install.py"
BACKUP = ROOT / "tools" / "fm1_backup.py"
DEFAULT_FW = ROOT / "releases" / "vena-usb-1.0.fwsc"
MANUAL = ROOT / "INSTALL-RU.md"

BG = "#0a0a0a"
FG = "#e8e3d9"
DIM = "#8a8072"
BLOOD = "#ff2a1a"
ACID = "#c8ff00"


def py(*args):
    return [sys.executable, "-u", *map(str, args)]


class Launcher(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("VENA 1.0 — прошивка M-VAVE FM-1")
        self.configure(bg=BG)
        self.geometry("760x560")
        self.minsize(680, 480)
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
        self.say("Лаунчер не трогает USB сам: он вызывает tools/fm1_install.py и "
                 "tools/fm1_backup.py, те же, что и FirmWave.\n")

        self.after(200, self.drain)
        self.protocol("WM_DELETE_WINDOW", self.close)

    # ---------------------------------------------------------------- helpers
    def say(self, text, tag=None):
        self.log.insert("end", text + ("\n" if not text.endswith("\n") else ""), tag)
        self.log.see("end")

    def set_busy(self, busy):
        self.busy = busy
        state = "disabled" if busy else "normal"
        for b in self.buttons:
            b.configure(state=state)

    def run(self, cmd, title):
        if self.busy:
            return
        self.set_busy(True)
        self.status.configure(text=title + "…")
        self.say("\n$ " + " ".join(str(c) for c in cmd), "cmd")

        def work():
            try:
                p = subprocess.Popen(cmd, cwd=str(ROOT), stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, text=True, encoding="utf-8",
                                     errors="replace", bufsize=1)
                for line in p.stdout:
                    self.q.put(("out", line))
                code = p.wait()
                self.q.put(("done", code))
            except FileNotFoundError as e:
                self.q.put(("out", f"{e}\n"))
                self.q.put(("done", 127))
            except Exception as e:                      # noqa: BLE001 - show it to the user
                self.q.put(("out", f"Ошибка запуска: {e}\n"))
                self.q.put(("done", 1))

        threading.Thread(target=work, daemon=True).start()

    def drain(self):
        try:
            while True:
                kind, value = self.q.get_nowait()
                if kind == "out":
                    self.say(value.rstrip("\n"), "err" if "[!]" in value or "Error" in value else None)
                elif kind == "done":
                    self.set_busy(False)
                    self.status.configure(text=f"Готово (код {value}). FM-1 подключён?" if value else "Готово.")
                    if value:
                        self.say(f"— процесс завершился с кодом {value}; см. подсказки в INSTALL-RU.md", "err")
        except queue.Empty:
            pass
        self.after(200, self.drain)

    # ----------------------------------------------------------------- actions
    def check_env(self):
        self.log.delete("1.0", "end")
        self.say(f"Python: {sys.version.split()[0]}  ({sys.executable})")
        ok = True
        try:
            import mido                                    # noqa: F401
            self.say("mido: установлен")
        except ImportError:
            ok = False
            self.say("mido: НЕ установлен — шаг 2", "err")
        try:
            import rtmidi                                 # noqa: F401
            self.say("python-rtmidi: установлен")
        except ImportError:
            ok = False
            self.say("python-rtmidi: НЕ установлен — шаг 2", "err")
        self.say("Пакет прошивки: " + (str(DEFAULT_FW) if DEFAULT_FW.exists() else
                                       "не найден (соберите: tools/build.py vena --no-ble)", "err" if not DEFAULT_FW.exists() else None))
        self.status.configure(text="Окружение в порядке." if ok else "Не хватает зависимостей.")

    def install_deps(self):
        self.run(py("-m", "pip", "install", "--user", "mido", "python-rtmidi"),
                 "Устанавливаю mido и python-rtmidi")

    def find_device(self):
        self.run(py(INSTALL, "--info"), "Ищу FM-1")

    def backup(self):
        path = filedialog.asksaveasfilename(
            title="Куда сохранить бэкап FM-1", defaultextension=".bin",
            initialfile="fm1-backup.bin", filetypes=[("Образ флеша", "*.bin"), ("Все файлы", "*.*")])
        if not path:
            return
        self.run(py(BACKUP, "backup", path), "Читаю флеш FM-1")

    def flash(self):
        default = str(DEFAULT_FW) if DEFAULT_FW.exists() else str(ROOT / "releases")
        path = filedialog.askopenfilename(
            title="Выберите прошивку .fwsc", initialdir=str(Path(default).parent),
            filetypes=[("Прошивка FM-1", "*.fwsc"), ("Все файлы", "*.*")])
        if not path:
            return
        if not messagebox.askyesno(
                "Прошиваем VENA?",
                "Перед прошивкой обязательно сделайте бэкап (шаг 4).\n\n"
                f"Пакет: {Path(path).name}\n\nПродолжить?"):
            return
        self.run(py(INSTALL, path, "--yes"), "Прошиваю VENA")

    def restore(self):
        path = filedialog.askopenfilename(
            title="Выберите бэкап .bin", filetypes=[("Образ флеша", "*.bin"), ("Все файлы", "*.*")])
        if not path:
            return
        if not messagebox.askyesno("Откатить?", f"Вернуть флеш из {Path(path).name}?\nТекущая прошивка будет заменена."):
            return
        self.run(py(BACKUP, "restore", path, "--yes"), "Восстанавливаю бэкап")

    def open_manual(self):
        if MANUAL.exists():
            os.startfile(str(MANUAL))                     # noqa: S606 - Windows shell open
        else:
            messagebox.showinfo("Инструкция", "INSTALL-RU.md не найден рядом с репозиторием.")

    def close(self):
        if self.busy and not messagebox.askyesno("Идёт операция", "Процесс ещё работает. Закрыть?"):
            return
        self.destroy()


def main():
    if os.name != "nt":
        print("Лаунчер рассчитан на Windows. На Linux/macOS используйте tools/fm1_install.py напрямую.")
    app = Launcher()
    app.mainloop()


if __name__ == "__main__":
    main()
