# OneWili API

Generated Python bindings for the FreeWili serial menu system.
Produced by the menutool API Generator - do not edit by hand;
regenerate from the firmware sources instead.

## Install

```
pip install -e .
```

## Quickstart

```python
import onewili

dev = onewili.connect()   # discovers the device with pyfwfinder
# every firmware menu is an attribute, e.g. dev.io - see docs/index.md

res = dev.some_menu.some_command(...)
match res:
    case onewili.Ok(value):
        print(value)
    case onewili.Err(message):
        print("failed:", message)

dev.close()
```

## Binary streaming

`connect(binary=True)` opens both the Main command port and FTDI binary port.
Commands remain available while a background reader receives binary frames.
Enable host streaming with `dev.hardware.system.event_host_streaming(1)`, then
start the producer (for example `dev.io.canfd.enable_canfd_stream(...)` or
`dev.io.logic_analyzer.start()`). FPGA power must be enabled for acquisition.

```python
import onewili
from onewili.binary_events import LogicAnalyzerReportEvent, CanRxReportEvent
from onewili.binary_framing import RawFrame

dev = onewili.connect(binary=True)
try:
    event = dev.binary_events.get(timeout=5)
    if isinstance(event, LogicAnalyzerReportEvent):
        values = list(event.digital_samples())  # chronological, relative to start pin
        pin_values = list(event.samples(event.gpio_start_pin))
        adc_values = list(event.analog_samples())  # chronological, interleaved
    elif isinstance(event, CanRxReportEvent):
        print(event.r0_canid, event.r1_filter_header_bits, event.data_words)
    elif isinstance(event, RawFrame):
        print(event.header_type, event.repeat_count, event.error, event.payload)
finally:
    dev.close()
```

For every frame unchanged, including future/unknown message types, use
`connect(binary=True, raw=True)`. `RawFrame.payload` is immutable bytes, including
embedded NULs. Known malformed payloads also arrive as raw frames in decoded mode;
they increment `dev.binary_stream.size_mismatches`. CAN reports retain all sixteen
data words (64 bytes) and controller header flags, including the DLC.

The default queue holds 256 events. Set `queue_size=` when opening; slow consumers
drop the oldest event and increment `dev.binary_stream.dropped_events`. Check
`last_error` for a disconnected reader. `close_binary()` leaves text commands
open; `open_binary()` can restart a failed reader. Reopening discards stale queued
events. `connect()` remembers a discovered FTDI port for a later `open_binary()`;
with an explicit `OneWili` constructor, pass `binary_port=` yourself.

Logic-analyzer `sample_data` preserves the original digital/analog buffers.
`digital_words` is in wire/ring order; `digital_samples()` rotates using
`buffer_head`, with LSB-first samples and `32 // bits_per_sample` samples per word.
An enabled analog buffer occupies the last 2048 bytes. The digital limit is
262144 words; the parser accepts the full 1 MiB digital buffer plus analog data
and the 44-byte report header. Helpers retain all samples, including any stale
FIFO prefix produced by firmware.

Run a complete PWM generation/capture/measurement check on an idle GPIO25:

```
python examples/capture_pwm.py --continuous --samples 262144 --captures 5
```

The example primes one capture, verifies frequency/duty across complete cycles,
saves sample bytes, and checks text commands during streaming. It documents the
FIFO-prefix exclusion used only for measurement. Cleanup stops capture, drives
the pin LOW, restores the host-streaming gate, and releases both ports.

## Peer streams

`dev.streams` passes best-effort datagrams of 1-128 bytes between OneWili
clients (the display CPU, the ESP32, the CM0 and this host), routed by the main
CPU, with the same meaning as `ow_stream_write` / `ow_stream_poll` /
`ow_stream_drops` in the C packages:

```python
from onewili.streams import Streams

dev.streams.write(Streams.DISPLAY, b"hello")
got = dev.streams.poll()          # (src, data) or None
print(dev.streams.drops())        # datagrams lost anywhere, free-running
```

A datagram the destination cannot take is dropped and counted, never waited
for. The main CPU queues a few datagrams for this host between polls, so poll
regularly.

## On/off settings

Every setting that is on or off has an explicit setter and getter next to
the method named after it, which toggles (as the hotkey does on the console):

```python
dev.io.modbus.set_enable(True)    # Ok(None) once the board reads back on
dev.io.modbus.get_enable()        # Ok(True) or Ok(False), no side effect
dev.io.modbus.enable()            # toggles, as before
```

The setter sends `<path> 1` / `<path> 0` (saved on the board like a toggle)
and then reads `<path>?` to confirm the value took; the getter sends only
`<path>?`. A board whose firmware predates explicit on/off values toggles
instead, and the setter then returns Err rather than a wrong Ok.

## Events

Boards also send text events on their own (`[*name <ts> <seq> <payload> <0/1>]`):
bus traffic, knob turns, stream reports. They queue in arrival order until read,
and commands never discard them, so a script can send commands between reads:

```python
for ev in dev.listen("j1708", duration=10):     # 10 s of J1708 events
    print(ev.name, ev.sequence, ev.fields or ev.tokens, ev.success)

ev = dev.next_event(timeout=1.0)                # oldest event of any kind, or None
ev = dev.next_event(timeout=1.0, paths=["modbus", "rotary"])
dev.clear_events()                              # drop whatever is queued
```

`paths` takes event names, menu objects (their declared events) or a list of both;
events it passes over stay queued for a later read. `listen()` ends after
`timeout` seconds without an event or `duration` seconds in all, or runs until
you break out. Each `onewili.Event` has `name`, `timestamp_ns`, `sequence`
(shared with command replies), `text` (the payload), `tokens`, `success` (the
final 0/1), `event_id` (stable OneWili ID), `raw`, and `fields`: the payload
decoded by name when the firmware declares the event's fields
(`onewili/event_specs.py`), else None. `dev._transport.events` still holds the
raw frames for older code; read one way or the other, not both.

## Binary streaming

`connect(binary=True)` opens both the Main command port and FTDI binary port.
Commands remain available while a background reader receives binary frames.
Enable host streaming with `dev.hardware.system.event_host_streaming(1)`, then
start the producer (for example `dev.io.canfd.enable_canfd_stream(...)` or
`dev.io.logic_analyzer.start()`). FPGA power must be enabled for acquisition.

```python
import onewili
from onewili.binary_events import LogicAnalyzerReportEvent, CanRxReportEvent
from onewili.binary_framing import RawFrame

dev = onewili.connect(binary=True)
try:
    event = dev.binary_events.get(timeout=5)
    if isinstance(event, LogicAnalyzerReportEvent):
        values = list(event.digital_samples())  # chronological, relative to start pin
        pin_values = list(event.samples(event.gpio_start_pin))
        adc_values = list(event.analog_samples())  # chronological, interleaved
    elif isinstance(event, CanRxReportEvent):
        print(event.r0_canid, event.r1_filter_header_bits, event.data_words)
    elif isinstance(event, RawFrame):
        print(event.header_type, event.repeat_count, event.error, event.payload)
finally:
    dev.close()
```

For every frame unchanged, including future/unknown message types, use
`connect(binary=True, raw=True)`. `RawFrame.payload` is immutable bytes, including
embedded NULs. Known malformed payloads also arrive as raw frames in decoded mode;
they increment `dev.binary_stream.size_mismatches`. CAN reports retain all sixteen
data words (64 bytes) and controller header flags, including the DLC.

The default queue holds 256 events. Set `queue_size=` when opening; slow consumers
drop the oldest event and increment `dev.binary_stream.dropped_events`. Check
`last_error` for a disconnected reader. `close_binary()` leaves text commands
open; `open_binary()` can restart a failed reader. Reopening discards stale queued
events. `connect()` remembers a discovered FTDI port for a later `open_binary()`;
with an explicit `OneWili` constructor, pass `binary_port=` yourself.

Logic-analyzer `sample_data` preserves the original digital/analog buffers.
`digital_words` is in wire/ring order; `digital_samples()` rotates using
`buffer_head`, with LSB-first samples and `32 // bits_per_sample` samples per word.
An enabled analog buffer occupies the last 2048 bytes. The digital limit is
262144 words; the parser accepts the full 1 MiB digital buffer plus analog data
and the 44-byte report header. Helpers retain all samples, including any stale
FIFO prefix produced by firmware.

Run a complete PWM generation/capture/measurement check on an idle GPIO25:

```
python examples/capture_pwm.py --continuous --samples 262144 --captures 5
```

The example primes one capture, verifies frequency/duty across complete cycles,
saves sample bytes, and checks text commands during streaming. It documents the
FIFO-prefix exclusion used only for measurement. Cleanup stops capture, drives
the pin LOW, restores the host-streaming gate, and releases both ports.

## Bus examples

Command-line scripts for the bus menus this firmware has (each takes `--help`;
`--port COMx` picks a board, otherwise `onewili.connect()` finds one):

- `examples/modbus_read.py` - Modbus RTU master: read a slave's coils, discrete inputs or registers (optionally write first, or poll)
- `examples/waveshare_io8.py` - console control of a Waveshare Modbus RTU IO 8CH: show, `--set N on|off`, `--all on|off`, `--watch`
- `examples/j1708_monitor.py` - SAE J1708 bus monitor (receive events) with a small SAE J1587 decode

## Menus

- `dev.io` - IO functions (hotkey `i`)
- `dev.gui` - GUI Functions (hotkey `g`)
- `dev.hardware` - Hardware Functions (hotkey `h`)
- `dev.wireless` - Wireless (hotkey `w`)
- `dev.scripting` - Scripting Functions (hotkey `s`)
- `dev.apps` - Apps functions (hotkey `a`)
- `dev.linux` - Linux Functions (hotkey `l`)
- `dev.logger` - Logger (hotkey `r`)

Full reference (shared across languages): [../docs/index.md](../docs/index.md)
