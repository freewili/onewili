"""Control a Waveshare Modbus RTU IO 8CH (8 digital inputs, 8 outputs) from the console.

The FreeWili is the Modbus RTU master on its RS-485 port; the module is the
slave. Device reference: https://www.waveshare.com/wiki/Modbus_RTU_IO_8CH
(factory defaults: unit 1, 9600 baud, 8N1; outputs are coils 0..7 - read
FC01, write FC05/FC0F; inputs are discrete inputs 0..7 - FC02; holding
register 0x8000 is the firmware version, 0x00C8 = 200 = V2.00).

Usage:
    python waveshare_io8.py                  show the inputs and outputs
    python waveshare_io8.py --set 3 on       output channel 3 on (channels 1..8)
    python waveshare_io8.py --set 1 on --set 2 off
    python waveshare_io8.py --all off        every output off
    python waveshare_io8.py --watch          live view, one line per change, Ctrl+C ends
    python waveshare_io8.py --unit 2 --baud 19200 --port COM23

The script enables Modbus on the board as master with the module's line
settings (saved on the board). Enabling Modbus turns SAE J1708 off: both use
the one RS-485 port.

Wiring: DB15 pin 4 (A) to the module's A+, pin 12 (B) to B-, pin 8 to GND
(a common ground is required). If the module stays silent, swap A and B. A
FreeWili 2 needs the Orca fitted and the header IO voltage at 3.3 V.

Needs only this onewili package, pyserial and result. Ctrl+C exits cleanly.
"""
from __future__ import annotations

import argparse
import sys
import time
from pathlib import Path

# Prefer the onewili package this example was generated with (../onewili).
_PKG = Path(__file__).resolve().parent.parent
if (_PKG / "onewili" / "__init__.py").is_file():
    sys.path.insert(0, str(_PKG))
import onewili  # noqa: E402

CHANNELS = 8
VERSION_REGISTER = 0x8000
PARITY = {"none": 0, "even": 1, "odd": 2}


def open_device(port: "str | None", serial: "str | None") -> onewili.OneWili:
    """The board on --port, else the one onewili.connect() finds."""
    if port:
        return onewili.OneWili(port).open()
    return onewili.connect(serial)


def check(result, what: str):
    """The Ok value of a Result, or exit with the error."""
    if result.is_err():
        raise SystemExit(f"{what}: {result.err()}")
    return result.ok()


def parse_status(text: str) -> dict:
    """'key=value key=value ...' -> dict."""
    return dict(tok.split("=", 1) for tok in text.split() if "=" in tok)


def setup_master(mb, args) -> None:
    """Role master, the module's line settings, Modbus on."""
    check(mb.role(0), "role master")                 # 0 master, 1 slave, 2 monitor
    check(mb.baud(args.baud), "baud")
    check(mb.parity(PARITY[args.parity]), "parity")
    check(mb.stop_bits(args.stop), "stop bits")
    check(mb.set_enable(True), "enable")             # on, whatever it was before
    st = parse_status(check(mb.show_status(), "status"))
    deadline = time.monotonic() + 6.0
    while st.get("state") != "run":
        if time.monotonic() > deadline:
            raise SystemExit(f"Modbus is not running: state={st.get('state')} why={st.get('why')}")
        time.sleep(0.2)
        res = mb.show_status()
        st = parse_status(res.ok()) if res.is_ok() else {}


class Io8:
    """The module's outputs (coils) and inputs (discrete inputs)."""

    def __init__(self, mb, unit: int) -> None:
        self.mb = mb
        self.unit = unit

    def _read(self, table: str, addr: int, count: int) -> "list[int] | None":
        res = self.mb.read_values(self.unit, table, addr, count)
        if res.is_err():
            return None
        return [int(v) for v in str(res.ok()[4]).split()]

    def outputs(self) -> "list[int] | None":
        return self._read("c", 0, CHANNELS)

    def inputs(self) -> "list[int] | None":
        return self._read("d", 0, CHANNELS)

    def version(self) -> str:
        v = self._read("h", VERSION_REGISTER, 1)
        return f"V{v[0] // 100}.{v[0] % 100:02d}" if v else "?"

    def set_output(self, channel: int, on: bool) -> str:
        res = self.mb.write_values(self.unit, "c", channel - 1, "1" if on else "0")    # FC05
        return "ok" if res.is_ok() else str(res.err())

    def set_all(self, on: bool) -> str:
        values = " ".join(["1" if on else "0"] * CHANNELS)                           # FC0F
        res = self.mb.write_values(self.unit, "c", 0, values)
        return "ok" if res.is_ok() else str(res.err())


def bits(values: "list[int] | None") -> str:
    if values is None:
        return "(no reply)".ljust(2 * CHANNELS - 1)
    return " ".join("#" if v else "." for v in values)


def show(io: Io8) -> None:
    print(f"Waveshare Modbus RTU IO 8CH, unit {io.unit}, firmware {io.version()}")
    print("channel  " + " ".join(str(c) for c in range(1, CHANNELS + 1)))
    print("outputs  " + bits(io.outputs()))
    print("inputs   " + bits(io.inputs()))
    print("(# = on, . = off)")


def watch(io: Io8, interval: float) -> None:
    numbers = " ".join(str(c) for c in range(1, CHANNELS + 1))
    print(f"watching unit {io.unit} (one line per change, Ctrl+C ends)")
    print(f"          out {numbers}   in {numbers}")
    last = None
    while True:
        now = (io.outputs(), io.inputs())
        if now != last:
            print(f"{time.strftime('%H:%M:%S')}  out {bits(now[0])}   in {bits(now[1])}", flush=True)
            last = now
        time.sleep(interval)


def on_off(text: str) -> bool:
    if text.lower() not in ("on", "off", "1", "0"):
        raise argparse.ArgumentTypeError("on or off")
    return text.lower() in ("on", "1")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--set", nargs=2, action="append", metavar=("CHANNEL", "on|off"),
                    help="switch one output channel 1..8 (repeatable)")
    ap.add_argument("--all", type=on_off, metavar="on|off", help="switch every output")
    ap.add_argument("--watch", action="store_true", help="live view until Ctrl+C")
    ap.add_argument("--interval", type=float, default=0.25, help="--watch poll period, s (default 0.25)")
    ap.add_argument("--unit", type=int, default=1, help="module address (default 1)")
    ap.add_argument("--baud", type=int, default=9600, help="default 9600")
    ap.add_argument("--parity", choices=list(PARITY), default="none", help="default none")
    ap.add_argument("--stop", type=int, choices=(1, 2), default=1, help="stop bits, default 1")
    ap.add_argument("--port", help="console serial port (default: discover)")
    ap.add_argument("--serial", help="device serial number, when several are connected")
    args = ap.parse_args()

    changes = []
    for channel, state in args.set or []:
        if not channel.isdigit() or not 1 <= int(channel) <= CHANNELS:
            ap.error(f"--set: channel {channel} is not 1..{CHANNELS}")
        try:
            changes.append((int(channel), on_off(state)))
        except argparse.ArgumentTypeError:
            ap.error(f"--set {channel}: {state!r} is not on or off")

    dev = open_device(args.port, args.serial)
    try:
        mb = dev.io.modbus
        setup_master(mb, args)
        io = Io8(mb, args.unit)
        if args.all is not None:
            print(f"all outputs {'on' if args.all else 'off'}: {io.set_all(args.all)}")
        for channel, on in changes:
            print(f"output {channel} {'on' if on else 'off'}: {io.set_output(channel, on)}")
        if args.watch:
            watch(io, args.interval)
        else:
            show(io)
    except KeyboardInterrupt:
        print()
    finally:
        dev.close()


if __name__ == "__main__":
    main()
