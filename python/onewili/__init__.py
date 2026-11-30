"""OneWili API - generated Python bindings for the FreeWili serial menu system."""
from __future__ import annotations

from result import Err, Ok, Result

from .device import OneWili
from .events import Event

__version__ = "0.1.0"
__all__ = ["OneWili", "Ok", "Err", "Result", "Event", "connect", "find_devices"]

# Boards whose binary event stream is a SECOND CDC on the board's own USB
# device instead of FW2's FTDI port: (VID, PID) -> (console interface number,
# binary-event interface number). pyfwfinder keys the binary port on the FTDI,
# reports one CDC per device and may not list these boards at all, so their
# ports are found through pyserial by USB interface number.
CDC_EVENT_BOARDS = {
    (0x093C, 0x2061): (0, 4),   # WILi Industrial (DEFCON-34 badge)
}


def find_devices():
    """All connected FreeWili devices (via pyfwfinder)."""
    import pyfwfinder

    return pyfwfinder.find_all()


def connect(serial: "str | None" = None, binary: bool = False, *, raw: bool = False,
            queue_size: int = 256) -> OneWili:
    """Find a FreeWili with pyfwfinder and open its Main-processor serial port.

    binary=True also opens the FTDI binary-event port (dev.binary_events) - on a
    CDC_EVENT_BOARDS board, its second CDC. Such a board is also found when
    pyfwfinder lists no device at all.
    """
    devices = find_devices()
    if serial is not None:
        devices = [d for d in devices if getattr(d, "serial", None) == serial]
    if not devices:
        boards = _cdc_event_boards(serial)
        if len(boards) > 1:
            raise RuntimeError(f"{len(boards)} FreeWili devices found; pass serial=...")
        if boards:
            ports = next(iter(boards.values()))
            if "main" not in ports:
                raise RuntimeError("FreeWili board found, but not its console serial port")
            if binary and "binary" not in ports:
                raise RuntimeError("FreeWili board found, but not its binary-event serial port")
            return _open(ports["main"], ports.get("binary"), binary, raw, queue_size)
        raise RuntimeError(
            "no FreeWili device found" + (f" with serial {serial!r}" if serial else "")
        )
    if len(devices) > 1:
        raise RuntimeError(f"{len(devices)} FreeWili devices found; pass serial=...")
    device = devices[0]
    try:
        binary_port = _binary_port(device)
    except RuntimeError:
        if binary:
            raise
        binary_port = None
    return _open(_main_port(device), binary_port, binary, raw, queue_size)


def _open(main_port, binary_port, binary, raw, queue_size) -> OneWili:
    dev = OneWili(main_port, binary_port=binary_port).open()
    if binary:
        try:
            dev.open_binary(raw=raw, queue_size=queue_size)
        except Exception:
            dev.close()   # don't leak the open text port when the binary open fails
            raise
    return dev


def _main_port(device) -> str:
    cdc_ports = _cdc_event_ports(device)
    if cdc_ports is not None:
        if "main" not in cdc_ports:
            raise RuntimeError(f"{getattr(device, 'name', device)!r}: console serial port not found")
        return cdc_ports["main"]
    ports = [u for u in device.usb_devices
             if "ftdi" not in str(getattr(u, "kind", "")).lower()
             and ("serial" in str(getattr(u, "kind", "")).lower()
                  or "fw2 v" in str(getattr(u, "name", "")).lower())]
    if not ports:
        raise RuntimeError(f"{getattr(device, 'name', device)!r}: no serial USB device found")
    main = [p for p in ports if "main" in str(getattr(p, "name", "")).lower()]
    return _port_path((main or ports)[0])


def _binary_port(device) -> str:
    candidates = list(getattr(device, "usb_devices", []))
    # kind is authoritative (pyfwfinder reports USBDeviceType.FTDI for the binary
    # interface); the name is only a fallback. Never match on the FW2 substring:
    # the MAIN serial port's name (FW2 v01) contains it too (verified on hardware).
    for u in candidates:
        if "ftdi" in str(getattr(u, "kind", "")).lower():
            return _port_path(u)
    for u in candidates:
        if "ftdi" in str(getattr(u, "name", "")).lower():
            return _port_path(u)
    cdc_ports = _cdc_event_ports(device)
    if cdc_ports is not None and "binary" in cdc_ports:
        return cdc_ports["binary"]
    listing = ", ".join(
        f"({getattr(u, 'kind', '?')}, {getattr(u, 'name', '?')})" for u in candidates
    ) or "none"
    raise RuntimeError(
        "could not identify the FTDI binary port among usb_devices: " + listing
        + " - adjust the match in _binary_port()"
    )


def _cdc_event_ports(device):
    """{"main": port, "binary": port} when a pyfwfinder device is a
    CDC_EVENT_BOARDS board, else None (every other board: untouched)."""
    for u in getattr(device, "usb_devices", []):
        if (getattr(u, "vid", None), getattr(u, "pid", None)) in CDC_EVENT_BOARDS:
            boards = _cdc_event_boards(getattr(u, "serial", None) or None)
            if not boards:
                boards = _cdc_event_boards()
                if len(boards) != 1:
                    return {}
            return next(iter(boards.values()))
    return None


def _cdc_event_boards(usb_serial: "str | None" = None) -> dict:
    """CDC_EVENT_BOARDS boards pyserial can see, as {USB serial number:
    {"main": port, "binary": port}}; only the one matching usb_serial if given."""
    from serial.tools import list_ports

    boards: dict = {}
    for port in list_ports.comports():
        itfs = CDC_EVENT_BOARDS.get((port.vid, port.pid))
        if itfs is None:
            continue
        number = _usb_interface_number(port)
        role = "main" if number == itfs[0] else "binary" if number == itfs[1] else None
        if role is not None:
            boards.setdefault(port.serial_number or "", {})[role] = port.device
    if usb_serial is not None:
        boards = {key: value for key, value in boards.items() if key == usb_serial}
    return boards


def _usb_interface_number(port):
    """bInterfaceNumber of a pyserial port: its location ends ":x.N" on Windows
    (from MI_0N) and ":1.N" on Linux; None where it carries none (macOS)."""
    _head, colon, tail = (getattr(port, "location", None) or "").rpartition(":")
    _config, dot, number = tail.rpartition(".")
    if not colon or not dot or not number.isdigit():
        return None
    return int(number)


def _port_path(usb) -> str:
    for attr in ("port", "path", "port_name", "location"):
        value = getattr(usb, attr, None)
        if value:
            return str(value)
    raise RuntimeError("could not determine the serial port path from pyfwfinder")
