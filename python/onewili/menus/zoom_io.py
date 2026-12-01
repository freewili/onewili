"""ZoomIO Functions menu - generated from fwMenuZoomIO. Do not edit."""
from __future__ import annotations

from result import Result

from .. import encoding
from ..menubase import MenuBase
from ..transport import Transport


class ZoomIO(MenuBase):
    r"""ZoomIO Functions (``s\b``)."""

    #: Spontaneous event frames this menu emits (match Transport.events
    #: frames by id). payload lists (name, wire_type) pairs.
    EVENTS = {
        "zoomio": {"binary": False, "payload": [("status", "decU8"), ("start_ns", "decS64"), ("duration_ns", "decU64"), ("length", "decU16"), ("offset", "decU16"), ("data_bytes", "hexbytes")], "description": "One chunk of a ZoomIO output message (Stream ZoomIO Data o on): status (non-zero = earlier messages were lost: bit 0 Overflow, bit 1 Oversize), the start time and duration in nanoseconds on the event clock, the whole message length, this chunk's offset within it, then at most 64 data bytes in hex. A longer message is several events with rising offsets; length and offset let a client reassemble it. An empty message is one event with length 0 and no bytes"},
        "zoomioReport": {"binary": True, "header_type": 3, "payload": [("time_stamp_ns", "decU64"), ("duration_ns", "decU64"), ("length", "decU16"), ("status", "decU8"), ("data_bytes", "hexbytes")], "description": "ZoomIO output message report (binary API, Stream ZoomIO Data o on): start time and duration in nanoseconds on the event clock, the message length, status (non-zero = earlier messages were lost: bit 0 Overflow, bit 1 Oversize), then the whole message's data bytes zero-padded to a multiple of 4. One frame per message; a frame that does not fit the binary queue is skipped"},
    }

    def enable_rx_stream(self, enable: int) -> Result:
        r"""Stream ZoomIO Data.

        Wire: ``s\b\o``

        Enables or disables the host text and binary streams of ZoomIO output messages.

        # Stream ZoomIO Data

Enable or disable the host text and binary streams of ZoomIO output messages.

## Argument

- `enable` (`decS32`) — `1` to start streaming, `0` to stop.

## Behavior

Every message the ZoomIO program sends (`pktstartout` to `pktdoneout`) is emitted as one or more console events named `zoomio`. Each event carries at most 64 data bytes, so a longer message becomes several events with rising offsets. The payload is:

`<status> <startNs> <durationNs> <length> <offset> <hex bytes separated by spaces>`

- `status`, `length` and `offset` are decimal. A non-zero `status` means earlier messages were lost: bit 0 is Overflow (the output FIFO was full), bit 1 is Oversize (a message was longer than the program's output FIFO).
- `startNs` and `durationNs` are nanoseconds on the same clock as every other FreeWili event. `startNs` is when the program started the packet.
- `length` is the whole message; `offset` is where this event's bytes start within it.
- An empty message is one event with `length` 0, `offset` 0 and no bytes.

The main loop drains the output FIFO every pass whether or not streaming is enabled, so other readers keep receiving. Streaming only controls the two host streams, and the host event mute (`0x05` / `0x06`, `hae`) still applies to both.

## Binary stream

Each message is also sent as one `zoomioReport` frame on the binary event stream: the start time and duration in nanoseconds, the length, the status, then the whole message's data bytes zero-padded to a multiple of 4. A frame that does not fit the binary queue is skipped; it is not retried and no status reports it.

## Examples

```
o 1   # start streaming output messages to the host
o 0   # stop streaming
```

## Returns

- `success=basic` — `true` if the argument parsed successfully, `false` on invalid input.

## Notes

- Streaming does not change ZoomIO transmit behavior or the schedule table.
- Pair with `w` (Write to FIFO) to drive input while observing the program's output.

        Enter 1 to enable 0 to disable

        Args:
            enable: enable (decS32).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("o", [encoding.enc_int(enable)], [])

    def send_data(self, delay: int, data: bytes | bytearray) -> Result:
        r"""Write to FIFO.

        Wire: ``s\b\w``

        Writes one message to the ZoomIO input FIFO. With the schedule table running, it is sent in place of the next due entry, and its delay sets the gap before the table continues.

        # Write to FIFO

Writes one message to the loaded ZoomIO program's input FIFO. The program reads it with `pktwaitin` or `pktstartin`.

## Arguments

- `delay` (`decS32`) - microseconds. With the schedule table off the message is written at once and the delay has no effect. With the table running, the message waits for the next scheduled send time and is sent in place of the entry that was due; the table does not advance, so that entry is sent next, after this delay.
- `data` (`byteArray`) - the message bytes, hex, separated by spaces. A console command carries at most 256 bytes.

A message can be written after Load (`l`) and before Run (`r`): starting the program keeps it.

## Failures

The write is refused, never truncated, and the frame carries one of:

- `no program loaded` - no Load has succeeded, or the last one failed.
- `input FIFO has no slots` - the program gave the input FIFO 0 slots.
- `input FIFO full` - not enough free slots now; the next message that is written carries the overflow status.
- `message longer than input FIFO` - more bytes than the whole input FIFO holds.

## Example

```
w 0 01 02 03
```

        Enter delay us and Hex Data Byte(s) Separated By Spaces

        Args:
            delay: delay (decS32).
            data: data (byteArray).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("w", [encoding.enc_int(delay), encoding.enc_bytes(data)], [])

    def update_table_data(self, table_index: int, delay: int, data: bytes | bytearray) -> Result:
        r"""Update Schedule Table.

        Wire: ``s\b\u``

        Sets one schedule-table entry: its message and the delay in microseconds from sending it to sending the next entry.

        # Update Schedule Table

Sets one entry of the schedule table. The table sends its entries to the ZoomIO input FIFO in order, one after another, and repeats.

## Arguments

- `tableIndex` (`decS32`) - the entry, from 0. It must be below the number of entries set with `p`.
- `delay` (`decS32`) - microseconds from when this entry is sent until the next entry is sent. It is the send-to-send time, not a gap after the ZoomIO program finishes with the entry.
- `data` (`byteArray`) - the message bytes, hex, separated by spaces. A console command carries at most 256 bytes.

## Behavior

- The table holds up to 32 slots of 64 bytes, shared by all entries; an entry longer than 64 bytes takes several slots. Updating an entry that is already set replaces it.
- An entry longer than the loaded program's input FIFO is refused.
- Delays use the system timer in microseconds.

## Failures

- `entry index out of range` - the index is not below the entry count.
- `schedule table full` - the entries would need more than 32 slots.
- `message longer than input FIFO` - more bytes than the loaded program's whole input FIFO holds.
- `PSRAM not powered` - the table lives in PSRAM, which is off.

## Example

```
p 2
u 0 100 01 02 03
u 1 300 04
```

        Enter Table Index, delay us and hex data byte(s) Separated By Spaces

        Args:
            table_index: table_index (decS32).
            delay: delay (decS32).
            data: data (byteArray).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("u", [encoding.enc_int(table_index), encoding.enc_int(delay), encoding.enc_bytes(data)], [])

    def enable_schedule_table(self, number_of_entries: int) -> Result:
        r"""Setup Schedule Table.

        Wire: ``s\b\p``

        Sets the number of schedule-table entries (0 to disable). Entry 0 is sent at once and the table repeats forever.

        # Setup Schedule Table

Sets the number of entries in the schedule table, or turns the table off. The table sends timed messages to the loaded ZoomIO program's input FIFO.

## Argument

- `numberOfEntries` (`decS32`) - 0 to 32. 0 disables the table.

## Behavior

- Set the entries with `u`. An entry index must be below this number.
- Changing the count from 0 to a number, or to 0, restarts the table at entry 0.
- When the table starts, **entry 0 is sent at once**. An entry's delay is the time from sending that entry until the next one is sent. After the last entry the table wraps to entry 0 and repeats until it is disabled.
- If the ZoomIO program falls behind, messages wait in the input FIFO. If it fills, the table's next message is dropped and the next message the program receives carries the overflow status.
- A non-zero count drops the entries at or above it. Disabling keeps the entries, so the table can be switched back on.
- Delays use the system timer in microseconds.
- The table lives in PSRAM and uses one 32 KiB PSRAM block while it is set up.

## Failures

- `PSRAM not powered` - the PSRAM is off, so the table has nowhere to live.
- `message longer than input FIFO` - an entry set earlier is longer than the loaded program's input FIFO, so the table does not start.

## Example

```
p 2
u 0 100 01 02 03
u 1 300 04
```

        Enter number of table items, 0 to disable

        Args:
            number_of_entries: number_of_entries (decS32).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("p", [encoding.enc_int(number_of_entries)], [])

    def compile_test(self) -> Result:
        r"""Compile test.

        Wire: ``s\b\c``

        Compiles built-in ZoomIO milestone program and launches it on core1 as RISC-V

        Returns:
            Result: Ok(result: str) or Err(message).
        """
        return self._call("c", [], ["str"])

    def load(self, path: str) -> Result:
        r"""Load ZoomIO.

        Wire: ``s\b\l``

        Compile and load a ZoomIO program without starting it, so its input FIFO can be written before Run

        # Load ZoomIO

Compiles a `.zio` program and loads it without starting it. Loading stops a running program, delivers any output it left, then empties and sizes both packet FIFOs to the program's split. The input FIFO then accepts writes (`w`), and Run (`r`) with an empty path starts the program with them still queued.

## Argument

- `path` (`string`) - the script file, for example `1:/scripts/echo.zio`.

## Failures

The frame names the file that could not be opened, or lists each compile error as `zio line:col message`. A failed Load leaves no program loaded: writes and an empty-path Run then fail with `no program loaded` until a Load succeeds.

## Example

```
l 1:/scripts/echo.zio
w 0 01 02 03
r 
```

        Enter the .zio script path

        Args:
            path: path (string).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("l", [encoding.enc_str(path)], [])

    def run_zio(self, path: str) -> Result:
        r"""Run ZoomIO.

        Wire: ``s\b\r``

        Compile and run a ZoomIO program on the RISC-V core1; an empty path runs the loaded program

        # Run ZoomIO

Starts a ZoomIO program on the RISC-V core1.

## Argument

- `path` (`string`) - a script file to load and start in one step, as `l` then `r`. Leave it empty to start the program already loaded with `l`: at the console, answer the path prompt with Enter; as one command, send `r` followed by a space.

Starting clears the output FIFO, so a new run never delivers the previous run's messages. It keeps the input FIFO: messages written with `w` after Load are read by the program.

## Failures

- An empty path with no program loaded answers `no program loaded`.
- A path that cannot be opened or compiled fails as `l` does.
- The frame also says when core1 did not launch as RISC-V.

## Example

```
r 1:/scripts/echo.zio
r 
```

        Enter the .zio script path, or nothing to run the loaded program

        Args:
            path: path (string).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("r", [encoding.enc_str(path)], [])

    def stop_zio(self) -> Result:
        r"""Stop ZoomIO.

        Wire: ``s\b\s``

        Reset core1 to stop the running program

        Stop the running ZoomIO program

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("s", [], [])

    def enable_message_queue(self, enable: int) -> Result:
        r"""Enable ZoomIO Message Queue.

        Wire: ``s\b\e``

        Turns on or off the queue that keeps ZoomIO output messages for scripts on the device, which read them with m. It keeps the 15 newest messages in one 32 KiB PSRAM block.

        # Enable ZoomIO Message Queue

Turns on or off a queue that keeps ZoomIO output messages for scripts running on the device (rThon, WASM), which read them with `m` (Read ZoomIO Message). A script on the device never sees the `zoomio` event lines a host receives, so this is how it gets the program's output.

## Argument

- `enable` (`decS32`) - `1` to turn the queue on, `0` to turn it off and empty it.

## Behavior

- The queue keeps the 15 newest messages, each up to 2,048 bytes. When it is full the oldest message is dropped, and the next message `m` returns carries the overflow status (bit 0).
- Turning it on when it is already on keeps its messages.
- While it is on it receives every message the program sends, whatever Stream ZoomIO Data (`o`) is set to.
- It uses one 32 KiB PSRAM block while it is on. If the PSRAM loses power the queue is emptied and messages that arrive meanwhile are not kept: `m` answers `PSRAM not powered`. Once the PSRAM is back, the next `m` starts a new, empty queue. If any messages were lost, the first message it keeps after that carries the overflow status (bit 0).

## Failures

- `PSRAM not powered` - the PSRAM is off.
- `PSRAM full` - the PSRAM is powered but has no free block.

## Example

```
e 1
m
```

        Enter 1 to enable 0 to disable

        Args:
            enable: enable (decS32).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("e", [encoding.enc_int(enable)], [])

    def read_message(self) -> Result:
        r"""Read ZoomIO Message.

        Wire: ``s\b\m``

        Returns the next chunk (up to 256 bytes) of the oldest message in the ZoomIO message queue (e): status, start time and duration in nanoseconds, the whole message length, the chunk's offset, whether more of the message follows, then the bytes in hex.

        # Read ZoomIO Message

Returns the next chunk of the oldest message in the ZoomIO message queue (`e`). A chunk holds up to 256 bytes, so a longer message takes several calls: keep calling while `more` is 1. The message leaves the queue with its last chunk.

## Returns

Fields in this order, space-separated:

- `status` - non-zero when earlier messages were lost. Bit 0 is Overflow (earlier messages were dropped because an output FIFO or this queue was full, or the queue's PSRAM lost power), bit 1 is Oversize (earlier messages were dropped because they were longer than the program's output FIFO); bits 2 to 7 are 0. Every chunk of a message carries its status.
- `startNs` - when the program started the message (`pktstartout`), in nanoseconds on the same clock as every other FreeWili event.
- `durationNs` - from `pktstartout` to `pktdoneout`, in nanoseconds.
- `length` - the whole message, in bytes.
- `offset` - where this chunk starts within the message.
- `more` - `1` while more of this message follows, `0` on its last chunk.
- `data` - this chunk's bytes in hex, space-separated. An empty message returns one chunk with no bytes.

## Failures

- `message queue not enabled` - turn the queue on with `e 1`.
- `no message` - the queue is empty.
- `PSRAM not powered` - the queue's PSRAM lost power.

## Example

```
m
0 1234567000 2000 3 0 0 0A 0B 0C   # a 3-byte message, nothing lost
```

## From a script on the device

rThon returns the fields as one list, the data bytes one element each: `[status, startNs, durationNs, length, offset, more, b0, b1, ...]`. `dev.ok` is 0 when the command failed, for example on an empty queue.

```
m = dev.scripting.zoom_io.read_message()
if dev.ok:
    n = m[3] - m[4]
    if n > 256:
        n = 256
    for i in range(n):
        b = m[6 + i]
```

WASM decodes the fields into typed outputs, the byte array last:

```
ow_scripting_zoom_io_read_message(dev, &status, &start_ns, &duration_ns, &length, &offset,
                                  &more, data, sizeof data, &data_len);
```

        Read the next chunk of the oldest queued ZoomIO message

        Returns:
            Result: Ok(status: int, start_ns: int, duration_ns: int, length: int, offset: int, more: bool, data: bytes | bytearray) or Err(message).
        """
        return self._call("m", [], ["int", "int", "int", "int", "int", "bool", "bytes"])

    def exec_probe(self) -> Result:
        r"""Probe Exec Window.

        Wire: ``s\b\x``

        Stages a known pattern in ZoomIO's SCRATCH_X exec window, runs the full core1 launch sequence, and reads it back

        Probe the SCRATCH_X execution window

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("x", [], [])
