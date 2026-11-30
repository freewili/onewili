"""Monitor an SAE J1708 bus through a FreeWili and decode common J1587 parameters.

Enables J1708 on the board's RS-485 port, turns its receive events on and
prints every message: arrival time, MID, data bytes, checksum ok/BAD, and for
J1587 MIDs (128..255) a decode of a few common parameters. Runs until Ctrl+C
(or --seconds); receive events are switched off again on the way out.

Usage:
    python j1708_monitor.py                      print received messages until Ctrl+C
    python j1708_monitor.py --own                also this board's own messages
    python j1708_monitor.py --own --send 8 80 54 6E   send one message first (priority, MID, data hex)
    python j1708_monitor.py --seconds 30 --port COM23
    python j1708_monitor.py --status 5          also the bus status every 5 s (commands
                                                 between event reads lose no events)

Enabling J1708 turns Modbus RTU off (and enabling Modbus turns J1708 off):
both use the one RS-485 port. J1708 stays enabled after the script ends.

Wiring: DB15 pin 4 = A (J1708+), pin 12 = B (J1708-), pin 8 = GND (a
common ground is required). J1708 idles recessive, held by bias resistors:
--bias on makes DB15 pin 13 source 5 V for them (4.7 kOhm pin 13 -> pin 4,
pin 12 -> pin 8). A FreeWili 2 needs the Orca fitted and the header IO
voltage at 3.3 V.

Decoded parameters (scalings as per SAE J1587; multi-byte values are
least-significant byte first):
    PID 84   road speed            0.5 mph per bit
    PID 96   fuel level            0.5 % per bit
    PID 110  engine coolant temp   1 degF per bit
    PID 168  battery potential     0.05 V per bit
    PID 190  engine speed          0.25 rpm per bit
    PID 247  total engine hours    0.05 h per bit
Other PIDs are printed as raw bytes.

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

# PID -> (name, scale per bit, unit), as per SAE J1587.
J1587_PIDS = {
    84: ("road speed", 0.5, "mph"),
    96: ("fuel level", 0.5, "%"),
    110: ("coolant temp", 1.0, "degF"),
    168: ("battery", 0.05, "V"),
    190: ("engine speed", 0.25, "rpm"),
    247: ("engine hours", 0.05, "h"),
}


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


def j1587_params(data: bytes) -> "list[tuple[int, bytes]]":
    """(PID, data bytes) pairs of a J1587 message body (MID and checksum
    removed). A PID's number sets its length: 0..127 one byte, 128..191 two,
    192..253 a count byte then that many; 254 escapes to proprietary data,
    255 extends to a page-2 PID (256 + the next byte, same length rule)."""
    out, i = [], 0
    while i < len(data):
        pid = data[i]
        i += 1
        if pid == 255 and i < len(data):
            pid = 256 + data[i]
            i += 1
        low = pid & 0xFF
        if low == 254:
            out.append((pid, data[i:]))
            break
        size = 1 if low < 128 else 2 if low < 192 else None
        if size is None:
            if i >= len(data):
                break
            size = data[i]
            i += 1
        out.append((pid, data[i:i + size]))
        i += size
    return out


def describe(pid: int, value: bytes) -> str:
    known = J1587_PIDS.get(pid)
    if known is None:
        return f"PID {pid}: {value.hex(' ').upper()}"
    name, scale, unit = known
    number = int.from_bytes(value, "little")
    return f"{name} {number * scale:g} {unit}"


def print_message(event: onewili.Event) -> None:
    # The fields the firmware declares for "j1708": arrival_us, mid and
    # data_bytes (the rest of the message, checksum last); the event's final
    # 0/1 (event.success) says whether the checksum is valid.
    fields = event.fields
    if not fields:
        print(f"(undecoded) {event.text}", flush=True)
        return
    arrival_us, mid, body = fields["arrival_us"], fields["mid"], fields["data_bytes"]
    data = body[:-1]
    csum = "ok" if event.success else "BAD"
    line = (f"{arrival_us / 1e6:12.6f}  MID {mid:3d} (0x{mid:02X})  "
            f"{data.hex(' ').upper() or '-':<40}  csum {body[-1:].hex().upper() or '--'} {csum}")
    if mid >= 128 and event.success:
        params = [describe(pid, value) for pid, value in j1587_params(data)]
        if params:
            line += "\n" + " " * 14 + "J1587: " + ", ".join(params)
    print(line, flush=True)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--own", action="store_true", help="also report this board's own messages")
    ap.add_argument("--send", nargs="+", metavar="HEX",
                    help="send one message first: priority (1..8), MID hex, data bytes hex")
    ap.add_argument("--bias", choices=("on", "off"), help="DB15 pin 13 bias supply (default: unchanged)")
    ap.add_argument("--seconds", type=float, help="stop after this long (default: until Ctrl+C)")
    ap.add_argument("--status", type=float, metavar="SECONDS",
                    help="also print the J1708 status this often while listening")
    ap.add_argument("--port", help="console serial port (default: discover)")
    ap.add_argument("--serial", help="device serial number, when several are connected")
    args = ap.parse_args()
    if args.send and len(args.send) < 3:
        ap.error("--send needs priority, MID and at least one data byte")

    dev = open_device(args.port, args.serial)
    j1708 = dev.io.j1708
    events_on = False
    try:
        was_on = check(j1708.get_enable(), "enable state")
        check(j1708.set_enable(True), "enable")
        if not was_on:
            print("J1708 enabled (Modbus RTU, which shares the port, is now off)")
        if args.bias is not None:
            check(j1708.set_bias5v_pin13(args.bias == "on"), "bias")
        st = parse_status(check(j1708.show_status(), "status"))
        deadline = time.monotonic() + 6.0
        while st.get("state") != "run":
            if time.monotonic() > deadline:
                raise SystemExit(f"J1708 is not running: state={st.get('state')} why={st.get('why')}")
            time.sleep(0.2)
            res = j1708.show_status()
            st = parse_status(res.ok()) if res.is_ok() else {}
        print(f"J1708 running, bias={st.get('bias')}")

        check(j1708.receive_events(2 if args.own else 1), "receive events")
        events_on = True
        if args.send:
            priority, mid = int(args.send[0]), int(args.send[1], 16)
            data = bytes(int(t, 16) for t in args.send[2:])
            # Ok((result, tries, checksum)); a failed send ("lost", "fault", ...)
            # comes back as Err carrying the same words.
            res = j1708.send_message(priority, mid, data)
            print(f"send MID 0x{mid:02X} {data.hex(' ').upper()}: "
                  f"{res.ok() if res.is_ok() else res.err()}")

        # Events queue up until read, and commands do not discard them: the
        # --status command below can run between reads without losing any.
        print("listening (Ctrl+C ends)...", flush=True)
        end = time.monotonic() + args.seconds if args.seconds else None
        next_status = time.monotonic() + args.status if args.status else None
        count = 0
        while end is None or time.monotonic() < end:
            event = dev.next_event(timeout=0.25, paths="j1708")
            if event is not None:
                print_message(event)
                count += 1
            if next_status is not None and time.monotonic() >= next_status:
                res = j1708.show_status()
                print(f"status: {res.ok() if res.is_ok() else res.err()}", flush=True)
                next_status += args.status
        print(f"{count} message(s)")
    except KeyboardInterrupt:
        print()
    finally:
        if events_on:
            j1708.receive_events(0)
        dev.close()


if __name__ == "__main__":
    main()
