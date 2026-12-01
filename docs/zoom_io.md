# ZoomIO Functions

`dev.scripting.zoom_io` - wire path `s\b` - generated from `fwMenuZoomIO`.

## enable_rx_stream

Stream ZoomIO Data. Enables or disables the host text and binary streams of ZoomIO output messages.

Requires power zone 6 (FPGA). See [Errors](errors.md).

#### Stream ZoomIO Data

Enable or disable the host text and binary streams of ZoomIO output messages.

##### Argument

- `enable` (`decS32`) — `1` to start streaming, `0` to stop.

##### Behavior

Every message the ZoomIO program sends (`pktstartout` to `pktdoneout`) is emitted as one or more console events named `zoomio`. Each event carries at most 64 data bytes, so a longer message becomes several events with rising offsets. The payload is:

`<status> <startNs> <durationNs> <length> <offset> <hex bytes separated by spaces>`

- `status`, `length` and `offset` are decimal. A non-zero `status` means earlier messages were lost: bit 0 is Overflow (the output FIFO was full), bit 1 is Oversize (a message was longer than the program's output FIFO).
- `startNs` and `durationNs` are nanoseconds on the same clock as every other FreeWili event. `startNs` is when the program started the packet.
- `length` is the whole message; `offset` is where this event's bytes start within it.
- An empty message is one event with `length` 0, `offset` 0 and no bytes.

The main loop drains the output FIFO every pass whether or not streaming is enabled, so other readers keep receiving. Streaming only controls the two host streams, and the host event mute (`0x05` / `0x06`, `hae`) still applies to both.

##### Binary stream

Each message is also sent as one `zoomioReport` frame on the binary event stream: the start time and duration in nanoseconds, the length, the status, then the whole message's data bytes zero-padded to a multiple of 4. A frame that does not fit the binary queue is skipped; it is not retried and no status reports it.

##### Examples

```
o 1   # start streaming output messages to the host
o 0   # stop streaming
```

##### Returns

- `success=basic` — `true` if the argument parsed successfully, `false` on invalid input.

##### Notes

- Streaming does not change ZoomIO transmit behavior or the schedule table.
- Pair with `w` (Write to FIFO) to drive input while observing the program's output.

Wire command: `s\b\o`

| Arg | Wire type |
|---|---|
| enable | decS32 |

Returns: none (Ok/Err only)

```python
dev.scripting.zoom_io.enable_rx_stream(enable: int) -> Result
```
```c
ow_status ow_scripting_zoom_io_enable_rx_stream(ow_device* dev, int32_t enable);
```
```rust
dev.scripting().zoom_io().enable_rx_stream(enable: i32) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.scripting.zoom_io.enable_rx_stream(enable)   # check dev.ok
```

## send_data

Write to FIFO. Writes one message to the ZoomIO input FIFO. With the schedule table running, it is sent in place of the next due entry, and its delay sets the gap before the table continues.

Requires power zone 6 (FPGA). See [Errors](errors.md).

#### Write to FIFO

Writes one message to the loaded ZoomIO program's input FIFO. The program reads it with `pktwaitin` or `pktstartin`.

##### Arguments

- `delay` (`decS32`) - microseconds. With the schedule table off the message is written at once and the delay has no effect. With the table running, the message waits for the next scheduled send time and is sent in place of the entry that was due; the table does not advance, so that entry is sent next, after this delay.
- `data` (`byteArray`) - the message bytes, hex, separated by spaces. A console command carries at most 256 bytes.

A message can be written after Load (`l`) and before Run (`r`): starting the program keeps it.

##### Failures

The write is refused, never truncated, and the frame carries one of:

- `no program loaded` - no Load has succeeded, or the last one failed.
- `input FIFO has no slots` - the program gave the input FIFO 0 slots.
- `input FIFO full` - not enough free slots now; the next message that is written carries the overflow status.
- `message longer than input FIFO` - more bytes than the whole input FIFO holds.

##### Example

```
w 0 01 02 03
```

Wire command: `s\b\w`

| Arg | Wire type |
|---|---|
| delay | decS32 |
| data | byteArray |

Returns: none (Ok/Err only)

```python
dev.scripting.zoom_io.send_data(delay: int, data: bytes | bytearray) -> Result
```
```c
ow_status ow_scripting_zoom_io_send_data(ow_device* dev, int32_t delay, const uint8_t* data, size_t data_len);
```
```rust
dev.scripting().zoom_io().send_data(delay: i32, data: &[u8]) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.scripting.zoom_io.send_data(delay, data)   # check dev.ok
```

## update_table_data

Update Schedule Table. Sets one schedule-table entry: its message and the delay in microseconds from sending it to sending the next entry.

#### Update Schedule Table

Sets one entry of the schedule table. The table sends its entries to the ZoomIO input FIFO in order, one after another, and repeats.

##### Arguments

- `tableIndex` (`decS32`) - the entry, from 0. It must be below the number of entries set with `p`.
- `delay` (`decS32`) - microseconds from when this entry is sent until the next entry is sent. It is the send-to-send time, not a gap after the ZoomIO program finishes with the entry.
- `data` (`byteArray`) - the message bytes, hex, separated by spaces. A console command carries at most 256 bytes.

##### Behavior

- The table holds up to 32 slots of 64 bytes, shared by all entries; an entry longer than 64 bytes takes several slots. Updating an entry that is already set replaces it.
- An entry longer than the loaded program's input FIFO is refused.
- Delays use the system timer in microseconds.

##### Failures

- `entry index out of range` - the index is not below the entry count.
- `schedule table full` - the entries would need more than 32 slots.
- `message longer than input FIFO` - more bytes than the loaded program's whole input FIFO holds.
- `PSRAM not powered` - the table lives in PSRAM, which is off.

##### Example

```
p 2
u 0 100 01 02 03
u 1 300 04
```

Wire command: `s\b\u`

| Arg | Wire type |
|---|---|
| table_index | decS32 |
| delay | decS32 |
| data | byteArray |

Returns: none (Ok/Err only)

```python
dev.scripting.zoom_io.update_table_data(table_index: int, delay: int, data: bytes | bytearray) -> Result
```
```c
ow_status ow_scripting_zoom_io_update_table_data(ow_device* dev, int32_t table_index, int32_t delay, const uint8_t* data, size_t data_len);
```
```rust
dev.scripting().zoom_io().update_table_data(table_index: i32, delay: i32, data: &[u8]) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.scripting.zoom_io.update_table_data(table_index, delay, data)   # check dev.ok
```

## enable_schedule_table

Setup Schedule Table. Sets the number of schedule-table entries (0 to disable). Entry 0 is sent at once and the table repeats forever.

#### Setup Schedule Table

Sets the number of entries in the schedule table, or turns the table off. The table sends timed messages to the loaded ZoomIO program's input FIFO.

##### Argument

- `numberOfEntries` (`decS32`) - 0 to 32. 0 disables the table.

##### Behavior

- Set the entries with `u`. An entry index must be below this number.
- Changing the count from 0 to a number, or to 0, restarts the table at entry 0.
- When the table starts, **entry 0 is sent at once**. An entry's delay is the time from sending that entry until the next one is sent. After the last entry the table wraps to entry 0 and repeats until it is disabled.
- If the ZoomIO program falls behind, messages wait in the input FIFO. If it fills, the table's next message is dropped and the next message the program receives carries the overflow status.
- A non-zero count drops the entries at or above it. Disabling keeps the entries, so the table can be switched back on.
- Delays use the system timer in microseconds.
- The table lives in PSRAM and uses one 32 KiB PSRAM block while it is set up.

##### Failures

- `PSRAM not powered` - the PSRAM is off, so the table has nowhere to live.
- `message longer than input FIFO` - an entry set earlier is longer than the loaded program's input FIFO, so the table does not start.

##### Example

```
p 2
u 0 100 01 02 03
u 1 300 04
```

Wire command: `s\b\p`

| Arg | Wire type |
|---|---|
| number_of_entries | decS32 |

Returns: none (Ok/Err only)

```python
dev.scripting.zoom_io.enable_schedule_table(number_of_entries: int) -> Result
```
```c
ow_status ow_scripting_zoom_io_enable_schedule_table(ow_device* dev, int32_t number_of_entries);
```
```rust
dev.scripting().zoom_io().enable_schedule_table(number_of_entries: i32) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.scripting.zoom_io.enable_schedule_table(number_of_entries)   # check dev.ok
```

## compile_test

Compile test. Compiles built-in ZoomIO milestone program and launches it on core1 as RISC-V

Requires power zone 6 (FPGA). See [Errors](errors.md).

Wire command: `s\b\c`

Returns: result (string)

```python
dev.scripting.zoom_io.compile_test() -> Result
```
```c
ow_status ow_scripting_zoom_io_compile_test(ow_device* dev, char* result, size_t result_cap);
```
```rust
dev.scripting().zoom_io().compile_test() -> Result<String, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.scripting.zoom_io.compile_test()   # returns value; check dev.ok
```

## load

Load ZoomIO. Compile and load a ZoomIO program without starting it, so its input FIFO can be written before Run

Requires power zone 6 (FPGA). See [Errors](errors.md).

#### Load ZoomIO

Compiles a `.zio` program and loads it without starting it. Loading stops a running program, delivers any output it left, then empties and sizes both packet FIFOs to the program's split. The input FIFO then accepts writes (`w`), and Run (`r`) with an empty path starts the program with them still queued.

##### Argument

- `path` (`string`) - the script file, for example `1:/scripts/echo.zio`.

##### Failures

The frame names the file that could not be opened, or lists each compile error as `zio line:col message`. A failed Load leaves no program loaded: writes and an empty-path Run then fail with `no program loaded` until a Load succeeds.

##### Example

```
l 1:/scripts/echo.zio
w 0 01 02 03
r 
```

Wire command: `s\b\l`

| Arg | Wire type |
|---|---|
| path | string |

Returns: none (Ok/Err only)

```python
dev.scripting.zoom_io.load(path: str) -> Result
```
```c
ow_status ow_scripting_zoom_io_load(ow_device* dev, const char* path);
```
```rust
dev.scripting().zoom_io().load(path: &str) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.scripting.zoom_io.load(path)   # check dev.ok
```

## run_zio

Run ZoomIO. Compile and run a ZoomIO program on the RISC-V core1; an empty path runs the loaded program

Requires power zone 6 (FPGA). See [Errors](errors.md).

#### Run ZoomIO

Starts a ZoomIO program on the RISC-V core1.

##### Argument

- `path` (`string`) - a script file to load and start in one step, as `l` then `r`. Leave it empty to start the program already loaded with `l`: at the console, answer the path prompt with Enter; as one command, send `r` followed by a space.

Starting clears the output FIFO, so a new run never delivers the previous run's messages. It keeps the input FIFO: messages written with `w` after Load are read by the program.

##### Failures

- An empty path with no program loaded answers `no program loaded`.
- A path that cannot be opened or compiled fails as `l` does.
- The frame also says when core1 did not launch as RISC-V.

##### Example

```
r 1:/scripts/echo.zio
r 
```

Wire command: `s\b\r`

| Arg | Wire type |
|---|---|
| path | string |

Returns: none (Ok/Err only)

```python
dev.scripting.zoom_io.run_zio(path: str) -> Result
```
```c
ow_status ow_scripting_zoom_io_run_zio(ow_device* dev, const char* path);
```
```rust
dev.scripting().zoom_io().run_zio(path: &str) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.scripting.zoom_io.run_zio(path)   # check dev.ok
```

## stop_zio

Stop ZoomIO. Reset core1 to stop the running program

Requires power zone 6 (FPGA). See [Errors](errors.md).

Wire command: `s\b\s`

Returns: none (Ok/Err only)

```python
dev.scripting.zoom_io.stop_zio() -> Result
```
```c
ow_status ow_scripting_zoom_io_stop_zio(ow_device* dev);
```
```rust
dev.scripting().zoom_io().stop_zio() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.scripting.zoom_io.stop_zio()   # check dev.ok
```

## enable_message_queue

Enable ZoomIO Message Queue. Turns on or off the queue that keeps ZoomIO output messages for scripts on the device, which read them with m. It keeps the 15 newest messages in one 32 KiB PSRAM block.

#### Enable ZoomIO Message Queue

Turns on or off a queue that keeps ZoomIO output messages for scripts running on the device (rThon, WASM), which read them with `m` (Read ZoomIO Message). A script on the device never sees the `zoomio` event lines a host receives, so this is how it gets the program's output.

##### Argument

- `enable` (`decS32`) - `1` to turn the queue on, `0` to turn it off and empty it.

##### Behavior

- The queue keeps the 15 newest messages, each up to 2,048 bytes. When it is full the oldest message is dropped, and the next message `m` returns carries the overflow status (bit 0).
- Turning it on when it is already on keeps its messages.
- While it is on it receives every message the program sends, whatever Stream ZoomIO Data (`o`) is set to.
- It uses one 32 KiB PSRAM block while it is on. If the PSRAM loses power the queue is emptied and messages that arrive meanwhile are not kept: `m` answers `PSRAM not powered`. Once the PSRAM is back, the next `m` starts a new, empty queue. If any messages were lost, the first message it keeps after that carries the overflow status (bit 0).

##### Failures

- `PSRAM not powered` - the PSRAM is off.
- `PSRAM full` - the PSRAM is powered but has no free block.

##### Example

```
e 1
m
```

Wire command: `s\b\e`

| Arg | Wire type |
|---|---|
| enable | decS32 |

Returns: none (Ok/Err only)

```python
dev.scripting.zoom_io.enable_message_queue(enable: int) -> Result
```
```c
ow_status ow_scripting_zoom_io_enable_message_queue(ow_device* dev, int32_t enable);
```
```rust
dev.scripting().zoom_io().enable_message_queue(enable: i32) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.scripting.zoom_io.enable_message_queue(enable)   # check dev.ok
```

## read_message

Read ZoomIO Message. Returns the next chunk (up to 256 bytes) of the oldest message in the ZoomIO message queue (e): status, start time and duration in nanoseconds, the whole message length, the chunk's offset, whether more of the message follows, then the bytes in hex.

#### Read ZoomIO Message

Returns the next chunk of the oldest message in the ZoomIO message queue (`e`). A chunk holds up to 256 bytes, so a longer message takes several calls: keep calling while `more` is 1. The message leaves the queue with its last chunk.

##### Returns

Fields in this order, space-separated:

- `status` - non-zero when earlier messages were lost. Bit 0 is Overflow (earlier messages were dropped because an output FIFO or this queue was full, or the queue's PSRAM lost power), bit 1 is Oversize (earlier messages were dropped because they were longer than the program's output FIFO); bits 2 to 7 are 0. Every chunk of a message carries its status.
- `startNs` - when the program started the message (`pktstartout`), in nanoseconds on the same clock as every other FreeWili event.
- `durationNs` - from `pktstartout` to `pktdoneout`, in nanoseconds.
- `length` - the whole message, in bytes.
- `offset` - where this chunk starts within the message.
- `more` - `1` while more of this message follows, `0` on its last chunk.
- `data` - this chunk's bytes in hex, space-separated. An empty message returns one chunk with no bytes.

##### Failures

- `message queue not enabled` - turn the queue on with `e 1`.
- `no message` - the queue is empty.
- `PSRAM not powered` - the queue's PSRAM lost power.

##### Example

```
m
0 1234567000 2000 3 0 0 0A 0B 0C   # a 3-byte message, nothing lost
```

##### From a script on the device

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

Wire command: `s\b\m`

Returns: status (decU8), start_ns (decS64), duration_ns (decU64), length (decU16), offset (decU16), more (bool), data (hexbytes)

```python
dev.scripting.zoom_io.read_message() -> Result
```
```c
ow_status ow_scripting_zoom_io_read_message(ow_device* dev, int32_t* status, int64_t* start_ns, uint64_t* duration_ns, int32_t* length, int32_t* offset, bool* more, uint8_t* data, size_t data_cap, size_t* data_len);
```
```rust
dev.scripting().zoom_io().read_message() -> Result<(i32, i64, u64, i32, i32, bool, Vec<u8>), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.scripting.zoom_io.read_message()   # returns value; check dev.ok
```

## exec_probe

Probe Exec Window. Stages a known pattern in ZoomIO's SCRATCH_X exec window, runs the full core1 launch sequence, and reads it back

Wire command: `s\b\x`

Returns: none (Ok/Err only)

```python
dev.scripting.zoom_io.exec_probe() -> Result
```
```c
ow_status ow_scripting_zoom_io_exec_probe(ow_device* dev);
```
```rust
dev.scripting().zoom_io().exec_probe() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.scripting.zoom_io.exec_probe()   # check dev.ok
```

## Events

Spontaneous frames this menu emits (not command responses). Text events arrive as `[*<id> ...]` frames (Python: `Transport.events`; C: `ow_poll_text_event`; Rust: `poll_event` -> `Event::Text`); binary events use the binary API below. The on-device rthon and WASM bindings do not receive event streams; menus that expose a polled receive command (for example `receive_canfd`) are the on-device path.

### `zoomio` (text)

One chunk of a ZoomIO output message (Stream ZoomIO Data o on): status (non-zero = earlier messages were lost: bit 0 Overflow, bit 1 Oversize), the start time and duration in nanoseconds on the event clock, the whole message length, this chunk's offset within it, then at most 64 data bytes in hex. A longer message is several events with rising offsets; length and offset let a client reassemble it. An empty message is one event with length 0 and no bytes

| Payload field | Wire type |
|---|---|
| status | decU8 |
| start_ns | decS64 |
| duration_ns | decU64 |
| length | decU16 |
| offset | decU16 |
| data_bytes | hexbytes |

### `zoomioReport` (binary)

ZoomIO output message report (binary API, Stream ZoomIO Data o on): start time and duration in nanoseconds on the event clock, the message length, status (non-zero = earlier messages were lost: bit 0 Overflow, bit 1 Oversize), then the whole message's data bytes zero-padded to a multiple of 4. One frame per message; a frame that does not fit the binary queue is skipped

Header type: 3 - payload struct `apiFrame_zoomioReport` (24 bytes):

| Field | C type | Offset |
|---|---|---|
| ui64TimeStampNs | uint64_t | 0 |
| ui64DurationNs | uint64_t | 8 |
| ui16Length | uint16_t | 16 |
| ui8Status | uint8_t | 18 |
| ui8Reserved0 | uint8_t | 19 |
| ui32Reserved1 | uint32_t | 20 |

Receive it:

```python
evt = dev.binary_events.get()   # ZoomioReportEvent
```
```c
ow_event ev;
if (ow_binary_poll(&bdev, &ev) == 1 && ev.kind == OW_EV_ZOOMIO_REPORT)
    { /* ev.u.zoomio_report.<field> */ }
```
```rust
if let Some(onewili::Event::ZoomioReport(e)) = dev.poll_event()? { /* e.<field> */ }
```
