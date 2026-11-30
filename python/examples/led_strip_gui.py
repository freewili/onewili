#!/usr/bin/env python3
"""Tkinter control panel for the FreeWili 2 serial LED strips, over OneWili.

Every device call goes through the generated bindings in
``onewili.menus.serial_leds`` - this is a front end for that API, not a
reimplementation of the console protocol.

Run it with an interpreter that has tkinter. The Espressif idf-python build
does not, so on a stock dev box use the system Python:

    "$LOCALAPPDATA/Programs/Python/Python313/python.exe" examples/led_strip_gui.py

Device calls happen on a worker thread so the window never blocks on serial,
and the strip-wide colour slider coalesces drags into one in-flight write
(dragging a slider would otherwise queue hundreds of set_leds calls).
"""
from __future__ import annotations

import queue
import sys
import threading
import tkinter as tk
from pathlib import Path
from tkinter import colorchooser, messagebox, ttk

# Allow running straight from the repo without installing the package.
sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from onewili import OneWili  # noqa: E402
from onewili.enums import owLEDLightShow, owSerialLEDType  # noqa: E402

MAX_STRIPS = 8
# fwSerialLEDManager::isValidStripPin()
VALID_GPIOS = [8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 25, 26, 27]
# fwSerialLEDManager::kJambuPins - channel 1..8 in order
JAMBU_PINS = [13, 14, 11, 15, 26, 25, 9, 10]


class Worker(threading.Thread):
    """Serialises device access: tkinter stays on the main thread, serial here."""

    def __init__(self, on_result):
        super().__init__(daemon=True)
        self._q: queue.Queue = queue.Queue()
        self._on_result = on_result
        self._dev: OneWili | None = None
        self._stop = threading.Event()

    # -- called from the UI thread -------------------------------------
    def submit(self, label, fn, coalesce_key=None):
        """Queue work. A coalesce_key drops any still-queued job with the same
        key, so dragging a slider does not pile up stale writes."""
        if coalesce_key is not None:
            kept = []
            while True:
                try:
                    item = self._q.get_nowait()
                except queue.Empty:
                    break
                if item[2] != coalesce_key:
                    kept.append(item)
            for item in kept:
                self._q.put(item)
        self._q.put((label, fn, coalesce_key))

    def stop(self):
        self._stop.set()
        self._q.put(None)

    # -- worker thread --------------------------------------------------
    def run(self):
        while not self._stop.is_set():
            item = self._q.get()
            if item is None:
                break
            label, fn, _key = item
            try:
                result = fn(self)
                self._on_result(label, result, None)
            except Exception as exc:  # keep the worker alive on any failure
                self._on_result(label, None, exc)
        if self._dev is not None:
            try:
                self._dev.close()
            except Exception:
                pass

    # -- device helpers, only touched on the worker thread ---------------
    def connect(self, port):
        if self._dev is not None:
            try:
                self._dev.close()
            except Exception:
                pass
        self._dev = OneWili(port).open()
        return self._dev

    @property
    def leds(self):
        if self._dev is None:
            raise RuntimeError("not connected")
        return self._dev.io.serial_leds


class App(ttk.Frame):
    def __init__(self, master):
        super().__init__(master, padding=10)
        self.grid(sticky="nsew")
        master.columnconfigure(0, weight=1)
        master.rowconfigure(0, weight=1)

        self._results: queue.Queue = queue.Queue()
        self.worker = Worker(lambda *a: self._results.put(a))
        self.worker.start()

        self.connected = False
        self.colour = (255, 255, 255)

        self._build()
        self.after(80, self._drain_results)

    # ------------------------------------------------------------------ UI
    def _build(self):
        self.columnconfigure(0, weight=1)
        row = 0

        # --- connection -------------------------------------------------
        conn = ttk.LabelFrame(self, text="Connection", padding=8)
        conn.grid(row=row, column=0, sticky="ew", pady=(0, 8)); row += 1
        conn.columnconfigure(1, weight=1)
        ttk.Label(conn, text="Port").grid(row=0, column=0, padx=(0, 6))
        self.port = tk.StringVar(value="COM9")
        ttk.Entry(conn, textvariable=self.port, width=12).grid(row=0, column=1, sticky="w")
        self.btn_connect = ttk.Button(conn, text="Connect", command=self._connect)
        self.btn_connect.grid(row=0, column=2, padx=6)
        self.lbl_state = ttk.Label(conn, text="disconnected", foreground="#a33")
        self.lbl_state.grid(row=0, column=3, padx=6)

        # --- strip selection + configuration -----------------------------
        cfg = ttk.LabelFrame(self, text="Strip configuration", padding=8)
        cfg.grid(row=row, column=0, sticky="ew", pady=(0, 8)); row += 1

        ttk.Label(cfg, text="Strip").grid(row=0, column=0)
        self.strip = tk.IntVar(value=0)
        ttk.Spinbox(cfg, from_=0, to=MAX_STRIPS - 1, width=4,
                    textvariable=self.strip).grid(row=0, column=1, padx=(4, 12))

        ttk.Label(cfg, text="GPIO").grid(row=0, column=2)
        self.gpio = tk.IntVar(value=25)
        ttk.Combobox(cfg, values=VALID_GPIOS, textvariable=self.gpio, width=5,
                     state="readonly").grid(row=0, column=3, padx=(4, 12))

        ttk.Label(cfg, text="LEDs").grid(row=0, column=4)
        self.length = tk.IntVar(value=100)
        ttk.Spinbox(cfg, from_=1, to=1024, width=6,
                    textvariable=self.length).grid(row=0, column=5, padx=(4, 12))

        ttk.Label(cfg, text="Type").grid(row=0, column=6)
        self.led_type = tk.StringVar(value="rgb")
        ttk.Combobox(cfg, values=["rgb", "rgbw"], textvariable=self.led_type,
                     width=6, state="readonly").grid(row=0, column=7, padx=(4, 12))

        self.inverted = tk.BooleanVar(value=False)
        ttk.Checkbutton(cfg, text="inverted", variable=self.inverted).grid(row=0, column=8)

        ttk.Button(cfg, text="Apply", command=self._configure).grid(row=0, column=9, padx=(12, 0))
        ttk.Button(cfg, text="Disable", command=self._disable).grid(row=0, column=10, padx=4)

        # --- colour ------------------------------------------------------
        col = ttk.LabelFrame(self, text="Colour", padding=8)
        col.grid(row=row, column=0, sticky="ew", pady=(0, 8)); row += 1
        col.columnconfigure(5, weight=1)

        self.swatch = tk.Canvas(col, width=46, height=28, bd=1, relief="solid",
                                highlightthickness=0)
        self.swatch.grid(row=0, column=0, rowspan=2, padx=(0, 10))
        self._paint_swatch()
        ttk.Button(col, text="Pick colour...", command=self._pick).grid(row=0, column=1)

        for i, (name, rgb) in enumerate([("White", (255, 255, 255)), ("Red", (255, 0, 0)),
                                         ("Green", (0, 255, 0)), ("Blue", (0, 0, 255)),
                                         ("Off", (0, 0, 0))]):
            ttk.Button(col, text=name, width=6,
                       command=lambda c=rgb: self._set_colour(c)).grid(row=1, column=1 + i, padx=2, pady=(6, 0))

        ttk.Label(col, text="Brightness").grid(row=0, column=2, padx=(16, 4))
        self.brightness = tk.IntVar(value=60)
        ttk.Scale(col, from_=0, to=100, orient="horizontal", variable=self.brightness,
                  command=lambda _e: self._apply_colour(live=True)).grid(row=0, column=3,
                                                                        columnspan=3, sticky="ew")
        self.lbl_bright = ttk.Label(col, text="60%")
        self.lbl_bright.grid(row=0, column=6, padx=6)

        rng = ttk.Frame(col)
        rng.grid(row=2, column=0, columnspan=7, sticky="w", pady=(8, 0))
        ttk.Label(rng, text="Apply to pixels - start").pack(side="left")
        self.start = tk.IntVar(value=0)
        ttk.Spinbox(rng, from_=0, to=1023, width=6, textvariable=self.start).pack(side="left", padx=4)
        ttk.Label(rng, text="count (0 = whole strip)").pack(side="left")
        self.count = tk.IntVar(value=0)
        ttk.Spinbox(rng, from_=0, to=1024, width=6, textvariable=self.count).pack(side="left", padx=4)
        ttk.Button(rng, text="Apply colour", command=self._apply_colour).pack(side="left", padx=(12, 0))

        # --- light shows ---------------------------------------------------
        show = ttk.LabelFrame(self, text="Light show", padding=8)
        show.grid(row=row, column=0, sticky="ew", pady=(0, 8)); row += 1
        self.show = tk.StringVar(value="MANUAL")
        ttk.Combobox(show, values=[s.name for s in owLEDLightShow], textvariable=self.show,
                     width=16, state="readonly").grid(row=0, column=0)
        ttk.Button(show, text="Run on this strip",
                   command=lambda: self._set_show(False)).grid(row=0, column=1, padx=6)
        ttk.Button(show, text="Run on all strips",
                   command=lambda: self._set_show(True)).grid(row=0, column=2)
        self.auto_show = tk.BooleanVar(value=False)
        ttk.Checkbutton(show, text="Auto Show (follow the Light Show app)",
                        variable=self.auto_show,
                        command=self._auto_show).grid(row=0, column=3, padx=(16, 0))

        # --- presets / status ----------------------------------------------
        misc = ttk.LabelFrame(self, text="Jambu Orca preset & status", padding=8)
        misc.grid(row=row, column=0, sticky="ew", pady=(0, 8)); row += 1
        ttk.Label(misc, text="Strips").grid(row=0, column=0)
        self.jambu = tk.IntVar(value=8)
        ttk.Spinbox(misc, from_=1, to=8, width=4, textvariable=self.jambu).grid(row=0, column=1, padx=4)
        ttk.Button(misc, text="Enable Jambu Orca", command=self._jambu).grid(row=0, column=2, padx=6)
        ttk.Label(misc, text="(ch1..8 -> GPIO " + ",".join(map(str, JAMBU_PINS)) + ")",
                  foreground="#666").grid(row=0, column=3, padx=(8, 0))
        ttk.Button(misc, text="Show config", command=self._show_config).grid(row=0, column=4, padx=(16, 0))

        self.log = tk.Text(self, height=9, wrap="word", state="disabled")
        self.log.grid(row=row, column=0, sticky="nsew")
        self.rowconfigure(row, weight=1)

        self._set_enabled(False)

    def _set_enabled(self, on):
        state = "normal" if on else "disabled"
        for frame in self.winfo_children():
            if isinstance(frame, ttk.LabelFrame) and frame.cget("text") != "Connection":
                for child in frame.winfo_children():
                    try:
                        child.configure(state=state)
                    except tk.TclError:
                        pass
                    for sub in child.winfo_children():
                        try:
                            sub.configure(state=state)
                        except tk.TclError:
                            pass

    def _paint_swatch(self):
        self.swatch.delete("all")
        self.swatch.create_rectangle(0, 0, 60, 40, fill="#%02x%02x%02x" % self.colour, width=0)

    def _say(self, text):
        self.log.configure(state="normal")
        self.log.insert("end", text + "\n")
        self.log.see("end")
        self.log.configure(state="disabled")

    # ------------------------------------------------------------- actions
    def _connect(self):
        port = self.port.get().strip()
        self._say(f"connecting to {port} ...")
        self.worker.submit("connect", lambda w: w.connect(port))

    def _scaled(self):
        """Colour scaled by the brightness slider."""
        k = self.brightness.get() / 100.0
        return tuple(int(round(c * k)) for c in self.colour)

    def _pick(self):
        rgb, _hexval = colorchooser.askcolor(color="#%02x%02x%02x" % self.colour,
                                             title="Strip colour")
        if rgb:
            self._set_colour(tuple(int(c) for c in rgb))

    def _set_colour(self, rgb):
        self.colour = rgb
        self._paint_swatch()
        self._apply_colour()

    def _apply_colour(self, live=False):
        self.lbl_bright.configure(text=f"{self.brightness.get()}%")
        if not self.connected:
            return
        r, g, b = self._scaled()
        strip = self.strip.get()
        start = self.start.get()
        count = self.count.get() or self.length.get()
        # live=True comes from the brightness drag: coalesce so only the latest
        # value is in flight.
        self.worker.submit(
            f"set_leds({strip}, {start}, {count}, {r},{g},{b})",
            lambda w: w.leds.set_leds(strip, start, count, r, g, b, 0),
            coalesce_key="colour" if live else None,
        )

    def _configure(self):
        strip, gpio = self.strip.get(), self.gpio.get()
        length = self.length.get()
        led_type = owSerialLEDType.RGBW if self.led_type.get() == "rgbw" else owSerialLEDType.RGB
        inv = self.inverted.get()
        self.worker.submit(
            f"configure_strip({strip}, gpio {gpio}, {length} LEDs)",
            lambda w: w.leds.configure_strip(strip, gpio, length, led_type, inv),
        )

    def _disable(self):
        strip = self.strip.get()
        self.worker.submit(
            f"disable strip {strip}",
            lambda w: w.leds.configure_strip(strip, 0, self.length.get(), owSerialLEDType.RGB, False),
        )

    def _set_show(self, every):
        show = owLEDLightShow[self.show.get()]
        target = -1 if every else self.strip.get()
        self.worker.submit(f"set_show({target}, {show.name})",
                           lambda w: w.leds.set_show(target, show))

    def _auto_show(self):
        on = self.auto_show.get()
        self.worker.submit(f"set_auto_show({on})", lambda w: w.leds.set_auto_show(on))

    def _jambu(self):
        n = self.jambu.get()
        self.worker.submit(f"enable_jambu_orca({n})", lambda w: w.leds.enable_jambu_orca(n))

    def _show_config(self):
        self.worker.submit("show_config", lambda w: w.leds.show_config())

    # ------------------------------------------------------------- results
    def _drain_results(self):
        while True:
            try:
                label, result, exc = self._results.get_nowait()
            except queue.Empty:
                break
            if exc is not None:
                self._say(f"{label}: ERROR {exc}")
                if label == "connect":
                    self.connected = False
                    self.lbl_state.configure(text="disconnected", foreground="#a33")
                    self._set_enabled(False)
                continue
            if label == "connect":
                self.connected = True
                self.lbl_state.configure(text="connected", foreground="#2a2")
                self.btn_connect.configure(text="Reconnect")
                self._set_enabled(True)
                self._say("connected")
                continue
            self._say(f"{label} -> {result}")
        self.after(80, self._drain_results)


def main():
    root = tk.Tk()
    root.title("FreeWili 2 - Serial LED control (OneWili)")
    root.geometry("860x620")
    app = App(root)

    def on_close():
        app.worker.stop()
        root.destroy()

    root.protocol("WM_DELETE_WINDOW", on_close)
    root.mainloop()


if __name__ == "__main__":
    main()
