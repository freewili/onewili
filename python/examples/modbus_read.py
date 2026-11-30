"""Read (and optionally write) a Modbus RTU slave through a FreeWili.

The board's RS-485 port becomes a Modbus RTU master: this script enables the
Modbus engine, sets the role to master and the line settings, then reads one
table of one slave and prints the decoded values.

Usage:
    python modbus_read.py c 0 8                          coils 0..7 of unit 1, 19200 8E1
    python modbus_read.py --baud 9600 --parity none d 0 8    discrete inputs, 9600 8N1
    python modbus_read.py --baud 9600 --parity none h 0x8000 1
    python modbus_read.py --unit 3 h 0 4 --write "100 0x20 -5"   write, then read back
    python modbus_read.py --poll 1 i 0 4                 read every second until Ctrl+C
    python modbus_read.py --port COM23 c 0 8             a specific console port

Tables: c coils (read FC01, write FC05/FC0F), d discrete inputs (FC02),
h holding registers (read FC03, write FC06/FC10), i input registers (FC04).
Addresses are 0-based protocol addresses (0x hex accepted). --write values are
0/1 for coils and 0..65535 (0x hex, or -32768..-1) for registers, written from
the same start address before the read.

The settings (role, baud, parity, stop bits) are saved on the board and stay
after the script ends. Enabling Modbus turns SAE J1708 off: both use the one
RS-485 port, so only one of them can run at a time.

Wiring (DB15 on the WILi Industrial badge; the Orca on a FreeWili 2):
    pin 4  = A, the non-inverting line (Modbus D1; many devices label it B or D+)
    pin 12 = B, the inverting line (Modbus D0)
    pin 8  = GND - a common ground with the slave is required
If the slave stays silent, swap A and B. --bias on makes DB15 pin 13 source
5 V for bias resistors (4.7 kOhm pin 13 -> pin 4, pin 12 -> pin 8); switch it
on at one node only. A FreeWili 2 needs the Orca fitted and the header IO
voltage at 3.3 V.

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

TABLES = {"c": "coils", "d": "discrete inputs", "h": "holding registers", "i": "input registers"}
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


def reply_words(result) -> "list[str]":
    """The reply words of a master request, ok or failed: a failed request
    ("timeout", "exception", ...) still carries its result words."""
    if result.is_ok():
        return [str(v) for v in result.ok()]
    msg = str(result.err())
    return msg.rsplit(" failed: ", 1)[1].split() if " failed: " in msg else ["error", msg]


def setup_master(mb, args) -> dict:
    """Role master, line settings, Modbus on; returns the running status."""
    check(mb.role(0), "role master")                 # 0 master, 1 slave, 2 monitor
    check(mb.baud(args.baud), "baud")
    check(mb.parity(PARITY[args.parity]), "parity")
    check(mb.stop_bits(args.stop), "stop bits")
    check(mb.set_enable(True), "enable")             # on, whatever it was before
    if args.bias is not None:
        check(mb.set_bias5v_pin13(args.bias == "on"), "bias")
    deadline = time.monotonic() + 6.0
    while True:
        res = mb.show_status()
        st = parse_status(res.ok()) if res.is_ok() else {}
        if st.get("state") == "run" or time.monotonic() > deadline:
            break
        time.sleep(0.2)
    if st.get("state") != "run":
        raise SystemExit(f"Modbus is not running: state={st.get('state')} why={st.get('why')}")
    print(f"Modbus master: {st.get('baud')} baud {st.get('fmt')}, bias={st.get('bias')}")
    return st


def read_once(mb, args) -> None:
    res = mb.read_values(args.unit, args.table, args.addr, args.count)
    words = reply_words(res)
    if res.is_err():
        exc = f" (exception {words[1]})" if words[0] == "exception" and len(words) > 1 else ""
        print(f"unit {args.unit} {TABLES[args.table]} {args.addr}: {words[0]}{exc}")
        return
    _result, _exc, turn_us, _count, values = res.ok()
    vals = [int(v) for v in str(values).split()]
    print(f"unit {args.unit} {TABLES[args.table]} {args.addr}..{args.addr + len(vals) - 1}"
          f" ({turn_us} us turnaround):")
    for i, v in enumerate(vals):
        a = args.addr + i
        shown = ("ON" if v else "off") if args.table in "cd" else f"{v} (0x{v:04X})"
        print(f"  {a:5d} (0x{a:04X}): {shown}")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("table", choices=sorted(TABLES), help="c coils, d discretes, h holding, i input")
    ap.add_argument("addr", type=lambda s: int(s, 0), help="start address (0-based, 0x hex ok)")
    ap.add_argument("count", type=int, help="1..2000 bits or 1..125 registers")
    ap.add_argument("--unit", type=int, default=1, help="slave unit id 1..247 (default 1)")
    ap.add_argument("--baud", type=int, default=19200, help="default 19200")
    ap.add_argument("--parity", choices=list(PARITY), default="even", help="default even")
    ap.add_argument("--stop", type=int, choices=(1, 2), default=1, help="stop bits, default 1")
    ap.add_argument("--bias", choices=("on", "off"), help="DB15 pin 13 bias supply (default: unchanged)")
    ap.add_argument("--write", metavar="VALUES", help='write these values first, e.g. "1 0 1" or "100 0x20"')
    ap.add_argument("--poll", type=float, metavar="SECONDS", help="repeat the read until Ctrl+C")
    ap.add_argument("--port", help="console serial port (default: discover)")
    ap.add_argument("--serial", help="device serial number, when several are connected")
    args = ap.parse_args()

    dev = open_device(args.port, args.serial)
    try:
        mb = dev.io.modbus
        setup_master(mb, args)
        if args.write:
            if args.table not in "ch":
                raise SystemExit("--write needs table c (coils) or h (holding registers)")
            words = reply_words(mb.write_values(args.unit, args.table, args.addr, args.write))
            print(f"write {args.write!r} at {args.addr}: {' '.join(words)}")
        while True:
            read_once(mb, args)
            if args.poll is None:
                break
            time.sleep(args.poll)
    except KeyboardInterrupt:
        print()
    finally:
        dev.close()


if __name__ == "__main__":
    main()
