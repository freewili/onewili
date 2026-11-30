# Modbus RTU

`dev.io.modbus` - wire path `i\x` - generated from `fwMenuModbus`.

## show_status

Status. Prints one line of key=value Modbus engine status: state role addr baud fmt rxFrames rxCrcErr rxFrameErr txFrames slaveReq slaveRsp slaveExc mstReq mstOk mstTimeout mstExc mstBad echoBad echoMissing evDrop pinFix why bias term, then rxBytes rxOverrun slaveBcast mstBcast lateDrop mstQueued t15Us t35Us mstTurnUs mstTurnMaxUs slvTurnUs slvTurnMaxUs events. state is off, wait (enabled, the board cannot carry the bus yet; why= says what is missing) or run. Wire-parseable, append-only

Prints the Modbus engine status as one line of key=value pairs.
rxFrames counts valid frames from other nodes, rxCrcErr frames with a bad CRC, rxFrameErr broken ones (a gap over 1.5 characters inside, a UART parity or framing error, under 4 or over 256 bytes). txFrames counts frames this board sent.
slaveReq / slaveBcast count requests for this unit / broadcasts; slaveRsp normal replies, slaveExc exception replies.
mstReq counts requests sent as master; mstOk valid replies, mstExc exception replies, mstTimeout no reply, mstBad replies that failed the checks, mstBcast broadcasts; lateDrop valid frames nobody was waiting for.
echoBad / echoMissing count own frames that came back different / incomplete through this board's receiver (a wiring or direction fault).
mstTurnUs and slvTurnUs are the last request-end to reply-start times on the wire, as master and as slave (the Max values the largest since Clear); expect t35Us plus well under a millisecond.
bias and term are DB15 pin 13 and the termination: on, off, wait:<reason> or off:<reason>.

Wire command: `i\x\s`

Returns: status (string)

```python
dev.io.modbus.show_status() -> Result
```
```c
ow_status ow_io_modbus_show_status(ow_device* dev, char* status, size_t status_cap);
```
```rust
dev.io().modbus().show_status() -> Result<String, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.show_status()   # returns value; check dev.ok
```

## read_values

Read. Master: reads coils (FC01), discrete inputs (FC02), holding registers (FC03) or input registers (FC04) from a slave and waits for the reply. Prints the result, the exception code (00 unless result is exception), the turnaround in microseconds, the value count and the values (0/1 for bits, decimal for registers)

Requires power zone 6 (FPGA). See [Errors](errors.md).

Needs Enable (e) on and Role (o) master.
A request waits for 3.5 characters of bus silence, then goes out; the slave must start answering within Response Timeout (m).
result is ok, exception (the code says why: 01 illegal function, 02 illegal address, 03 illegal value), timeout (no reply), crc / frame / too_short / byte_count / unit_mismatch (a reply that failed the checks), or off / role / full / invalid when the request was refused.
Addresses are 0-based protocol addresses. Count: 1..2000 bits or 1..125 registers.

Wire command: `i\x\r`

| Arg | Wire type |
|---|---|
| unit | decU8 |
| table | string |
| addr | decU16 |
| count | decU16 |

Returns: result (string), exception (hex8), turn_us (decU32), count (decU16), values (string)

```python
dev.io.modbus.read_values(unit: int, table: str, addr: int, count: int) -> Result
```
```c
ow_status ow_io_modbus_read_values(ow_device* dev, int32_t unit, const char* table, int32_t addr, int32_t count, char* result, size_t result_cap, uint8_t* exception, int32_t* turn_us, int32_t* count_out, char* values, size_t values_cap);
```
```rust
dev.io().modbus().read_values(unit: i32, table: &str, addr: i32, count: i32) -> Result<(String, u8, i32, i32, String), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.read_values(unit, table, addr, count)   # returns value; check dev.ok
```

## write_values

Write. Master: writes coils or holding registers and waits for the reply: one value uses FC05 / FC06, several FC0F / FC10. Values are 0/1 for coils, 0..65535 (or 0x hex, or -32768..-1) for registers. Unit 0 broadcasts: every slave applies it and none answers (result broadcast)

Requires power zone 6 (FPGA). See [Errors](errors.md).

Needs Enable (e) on and Role (o) master.
One value: Write Single Coil (05) or Write Single Register (06); two or more: Write Multiple Coils (0F, up to 1968) or Write Multiple Registers (10, up to 123).
The slave echoes the address and quantity (and for 05/06 the value); a different echo is reported as echo_mismatch.
After a broadcast the line stays quiet for 100 ms (the turnaround delay) before the next request.

Wire command: `i\x\w`

| Arg | Wire type |
|---|---|
| unit | decU8 |
| table | string |
| addr | decU16 |
| values | string |

Returns: result (string), exception (hex8), turn_us (decU32)

```python
dev.io.modbus.write_values(unit: int, table: str, addr: int, values: str) -> Result
```
```c
ow_status ow_io_modbus_write_values(ow_device* dev, int32_t unit, const char* table, int32_t addr, const char* values, char* result, size_t result_cap, uint8_t* exception, int32_t* turn_us);
```
```rust
dev.io().modbus().write_values(unit: i32, table: &str, addr: i32, values: &str) -> Result<(String, u8, i32), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.write_values(unit, table, addr, values)   # returns value; check dev.ok
```

## raw_request

Raw. Master: sends any function code with any data (CRC added) and prints the reply PDU (function code + data, no unit or CRC). Only the unit, the function code and an exception are checked -- for functions this firmware does not build, and for illegal requests on purpose

Requires power zone 6 (FPGA). See [Errors](errors.md).

Needs Enable (e) on and Role (o) master.
Example: 1 03 00 00 00 02 reads holding registers 0 and 1 of unit 1; 1 08 00 00 12 34 is a Diagnostics echo.
result is ok when a reply with the same unit and function code came back, exception with its code, timeout when nothing came.
replyBytes is the reply's function code and data as received.

Wire command: `i\x\x`

| Arg | Wire type |
|---|---|
| unit | decU8 |
| fc | hex8 |
| data | hexbytes |

Returns: result (string), exception (hex8), turn_us (decU32), reply_bytes (hexbytes)

```python
dev.io.modbus.raw_request(unit: int, fc: int, data: bytes | bytearray) -> Result
```
```c
ow_status ow_io_modbus_raw_request(ow_device* dev, int32_t unit, uint8_t fc, const uint8_t* data, size_t data_len, char* result, size_t result_cap, uint8_t* exception, int32_t* turn_us, uint8_t* reply_bytes, size_t reply_bytes_cap, size_t* reply_bytes_len);
```
```rust
dev.io().modbus().raw_request(unit: i32, fc: u8, data: &[u8]) -> Result<(String, u8, i32, Vec<u8>), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.raw_request(unit, fc, data)   # returns value; check dev.ok
```

## send_with_gap

Send With Gap. Receiver test aid: sends a raw request with the line held idle for gapUs microseconds after one byte, and/or with its CRC corrupted. A gap over t1.5 (see t15Us in Status) must make every receiver drop the frame (rxFrameErr), over t3.5 split it in two (rxCrcErr); a bad CRC must be ignored (rxCrcErr) -- the slave stays silent and this command reports timeout

Requires power zone 6 (FPGA). See [Errors](errors.md).

Builds the request like Raw (x) and queues it with a test fault.
gapUs: the line stays idle (driver still on) for this long after byte afterByte (0 = the unit address); 0 = no gap. Modbus allows at most 1.5 character times inside a frame: up to 19200 baud that is 1.5 x (11 / baud) s, above it 750 us; 3.5 characters (1750 us above 19200 baud) end the frame.
badCrc 1 inverts the low CRC byte.
Not something a real Modbus master ever sends.

Wire command: `i\x\g`

| Arg | Wire type |
|---|---|
| gap_us | decU32 |
| after_byte | decU8 |
| bad_crc | bool |
| unit | decU8 |
| fc | hex8 |
| data | hexbytes |

Returns: result (string), exception (hex8), turn_us (decU32), reply_bytes (hexbytes)

```python
dev.io.modbus.send_with_gap(gap_us: int, after_byte: int, bad_crc: bool, unit: int, fc: int, data: bytes | bytearray) -> Result
```
```c
ow_status ow_io_modbus_send_with_gap(ow_device* dev, int32_t gap_us, int32_t after_byte, bool bad_crc, int32_t unit, uint8_t fc, const uint8_t* data, size_t data_len, char* result, size_t result_cap, uint8_t* exception, int32_t* turn_us, uint8_t* reply_bytes, size_t reply_bytes_cap, size_t* reply_bytes_len);
```
```rust
dev.io().modbus().send_with_gap(gap_us: i32, after_byte: i32, bad_crc: bool, unit: i32, fc: u8, data: &[u8]) -> Result<(String, u8, i32, Vec<u8>), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.send_with_gap(gap_us, after_byte, bad_crc, unit, fc, data)   # returns value; check dev.ok
```

## receive_events

Events. Turns the Modbus console events on or off: [*modbus <ts> <seq> <src> <kind> <a> <b> <hex bytes...> <final>]. Mode 1 reports frames from other nodes (rx) and writes this slave applied (wr), mode 2 also this board's own frames (tx)

rx / tx events: kind is req, rsp, exc (request / response / exception, paired in the order they appear) or err (bad CRC or framing); then the frame's start and end time on the wire (microseconds since boot) and every byte incl. CRC; the final value is 1 for a valid frame.
wr events: kind c or h, the start address, the count and the values now in the table; final 1 = addressed to this unit, 0 = broadcast.
In the monitor role (o) this is the bus decoder. Up to 8 events go out per main-loop pass; frames that could not be kept count as evDrop in Status. Events are off at boot.

Wire command: `i\x\v`

| Arg | Wire type |
|---|---|
| mode | decU8 |

Returns: none (Ok/Err only)

```python
dev.io.modbus.receive_events(mode: int) -> Result
```
```c
ow_status ow_io_modbus_receive_events(ow_device* dev, int32_t mode);
```
```rust
dev.io().modbus().receive_events(mode: i32) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.receive_events(mode)   # check dev.ok
```

## clear_counters

Clear Counters. Zeros every Modbus counter and turnaround in Status (s). The engine, the queue and the slave table are unaffected

Sets rxFrames, rxCrcErr, rxFrameErr, txFrames, the slave and master counters, echoBad, echoMissing, evDrop, pinFix and the turnaround times back to 0.
Requests already queued still go out; the table keeps its values.
Clear before a test run, then read Status (s) after it: every counter then belongs to that run.

Wire command: `i\x\c`

Returns: none (Ok/Err only)

```python
dev.io.modbus.clear_counters() -> Result
```
```c
ow_status ow_io_modbus_clear_counters(ow_device* dev);
```
```rust
dev.io().modbus().clear_counters() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.clear_counters()   # check dev.ok
```

## table_get

Table Get. Reads this board's own slave table (what a master reads from it): coils 0..127, discrete inputs 0..63, holding registers 0..127, input registers 0..63. Prints the count and the values (0/1 for bits, decimal for registers)

The table answers requests in the slave role and the Modbus TCP server's local units (255, 0, Address); it keeps its values while Modbus is off, and starts all zero at boot.
A master's writes to this board land here: Table Get shows them.
On the badge with Knob Mirror (k) on, input registers 0..7 and discrete inputs 0..3 follow the knobs.

Wire command: `i\x\t`

| Arg | Wire type |
|---|---|
| table | string |
| addr | decU16 |
| count | decU16 |

Returns: count (decU16), values (string)

```python
dev.io.modbus.table_get(table: str, addr: int, count: int) -> Result
```
```c
ow_status ow_io_modbus_table_get(ow_device* dev, const char* table, int32_t addr, int32_t count, int32_t* count_out, char* values, size_t values_cap);
```
```rust
dev.io().modbus().table_get(table: &str, addr: i32, count: i32) -> Result<(i32, String), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.table_get(table, addr, count)   # returns value; check dev.ok
```

## table_put

Table Put. Writes this board's own slave table, including the read-only tables a master cannot write (discrete inputs, input registers): values 0/1 for bits, 0..65535 (or 0x hex, or -32768..-1) for registers

Sets what a master will read from this board in the slave role.
Discrete inputs and input registers can only be set here (Modbus has no function to write them).
The write is atomic with respect to the slave: a request never sees half of it.

Wire command: `i\x\u`

| Arg | Wire type |
|---|---|
| table | string |
| addr | decU16 |
| values | string |

Returns: none (Ok/Err only)

```python
dev.io.modbus.table_put(table: str, addr: int, values: str) -> Result
```
```c
ow_status ow_io_modbus_table_put(ow_device* dev, const char* table, int32_t addr, const char* values);
```
```rust
dev.io().modbus().table_put(table: &str, addr: i32, values: &str) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.table_put(table, addr, values)   # check dev.ok
```

## enable

Enable. When on, the Modbus RTU engine takes UART1 and GPIO8..11 and runs the bus through the RS-485 transceiver in the chosen Role. Turning it on turns SAE J1708 (i\v) off, and turning J1708 on turns Modbus off: they share the port. The UART menu, UART from scripts and serial-LED strips on those pins wait until it is off again. A FreeWili 2 needs the Orca fitted and the header IO voltage at 3.3 V; until then the engine waits and retries

Modbus and SAE J1708 share the one RS-485 port, so enabling one switches the other off (its Enable is cleared and saved) and says so.
While Modbus runs it owns UART1 (TX GPIO8, RX GPIO9) and the transceiver's DE (GPIO11) and /RE (GPIO10).
Status (s) shows state=run, or state=wait with why= naming what the board is missing (zone6_off, vio_..., no_orca).

Wire command: `i\x\e`

Returns: none (Ok/Err only)

```python
dev.io.modbus.enable() -> Result
```
```c
ow_status ow_io_modbus_enable(ow_device* dev);
```
```rust
dev.io().modbus().enable() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.enable()   # check dev.ok
```

## role

Role. master sends requests (Read, Write, Raw); slave answers requests for its Address from its table and applies broadcast writes; monitor only listens (never drives the bus) and reports every frame as events

One master per Modbus RTU bus; every other node is a slave or a listener.
master: Read (r), Write (w), Raw (x) and Send With Gap (g) work; this board never answers.
slave: answers unit Address (a) and broadcasts from the table (Table Get / Put); the reply starts 3.5 characters after the request ends.
monitor: listen-only, DE never driven; turn Events (v) on to see the traffic decoded.
A change applies at once (a request in flight ends as off).

Wire command: `i\x\o`

| Arg | Wire type |
|---|---|
| value |  |

Returns: none (Ok/Err only)

```python
dev.io.modbus.role(value: int) -> Result
```
```c
ow_status ow_io_modbus_role(ow_device* dev, int32_t value);
```
```rust
dev.io().modbus().role(value: i32) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.role(value)   # check dev.ok
```

## address

Address. This board's slave address (unit id) 1..247 in the slave role. Defaults: FreeWili 2 = 2, WILi Industrial badge = 3

In the slave role the board answers requests whose first byte is this address, and applies broadcasts (unit 0) without answering.
Every slave on a bus needs its own address.
The defaults keep a FreeWili 2 (2) and a badge (3) apart, and clear of the most common factory address 1.

Wire command: `i\x\a`

| Arg | Wire type |
|---|---|
| value |  |

Returns: none (Ok/Err only)

```python
dev.io.modbus.address(value: int) -> Result
```
```c
ow_status ow_io_modbus_address(ow_device* dev, int32_t value);
```
```rust
dev.io().modbus().address(value: i32) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.address(value)   # check dev.ok
```

## baud

Baud. Bus speed in bits per second, 1200..115200 (default 19200, the Modbus default)

Every node on the bus must use the same baud, parity and stop bits.
Common values: 9600, 19200, 38400, 57600, 115200.
The inter-frame gap (t3.5) is 3.5 character times up to 19200 baud and a fixed 1.75 ms above it.

Wire command: `i\x\f`

| Arg | Wire type |
|---|---|
| value |  |

Returns: none (Ok/Err only)

```python
dev.io.modbus.baud(value: int) -> Result
```
```c
ow_status ow_io_modbus_baud(ow_device* dev, int32_t value);
```
```rust
dev.io().modbus().baud(value: i32) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.baud(value)   # check dev.ok
```

## parity

Parity. Parity bit: none, even (default, the Modbus default) or odd

Modbus RTU frames are 8 data bits; the spec default is even parity with 1 stop bit (8E1).
With no parity the spec asks for 2 stop bits, but many devices use 8N1: set Stop Bits (n) to match the device.
A parity mismatch shows up as rxFrameErr in Status (s) on the receiving side.

Wire command: `i\x\p`

| Arg | Wire type |
|---|---|
| value |  |

Returns: none (Ok/Err only)

```python
dev.io.modbus.parity(value: int) -> Result
```
```c
ow_status ow_io_modbus_parity(ow_device* dev, int32_t value);
```
```rust
dev.io().modbus().parity(value: i32) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.parity(value)   # check dev.ok
```

## stop_bits

Stop Bits. Stop bits, 1 (default) or 2

A character is 1 start bit, 8 data bits, the parity bit (if any) and the stop bits: 10 to 12 bits.
The character time sets the 1.5 / 3.5-character gaps that frame Modbus RTU (t15Us / t35Us in Status).
Use 2 with parity none when the device follows the spec strictly (8N2).

Wire command: `i\x\n`

| Arg | Wire type |
|---|---|
| value |  |

Returns: none (Ok/Err only)

```python
dev.io.modbus.stop_bits(value: int) -> Result
```
```c
ow_status ow_io_modbus_stop_bits(ow_device* dev, int32_t value);
```
```rust
dev.io().modbus().stop_bits(value: i32) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.stop_bits(value)   # check dev.ok
```

## response_timeout

Response Timeout. Master: how long a slave has to START its reply after the request ended, 10..10000 ms (default 500)

If no reply byte arrives within this time the request ends as timeout and the next one waits for 3.5 characters of silence, so a late reply is dropped (lateDrop in Status), never taken for the next request's answer.
Slow devices or low baud rates may need more; the time counts from the end of the request, not its start.
A reply that started inside the time is always received in full, however long it is.

Wire command: `i\x\m`

| Arg | Wire type |
|---|---|
| value |  |

Returns: none (Ok/Err only)

```python
dev.io.modbus.response_timeout(value: int) -> Result
```
```c
ow_status ow_io_modbus_response_timeout(ow_device* dev, int32_t value);
```
```rust
dev.io().modbus().response_timeout(value: i32) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.response_timeout(value)   # check dev.ok
```

## termination

Termination. When on, the 120 ohm bus termination across A/B is switched in while Modbus runs (the badge's photorelay, the Orca's relay). Off by default

Terminate only the two nodes at the physical ends of a long bus.
Do not combine termination with the 4.7 kOhm bench bias of Bias 5V Pin 13: the 120 ohm load collapses that bias to 30..60 mV, inside the receivers' undefined band. A terminated bus needs a stiffer bias pair (450..650 ohm per side) or devices that bias the bus themselves.
Short bench cables work best with termination off.

Wire command: `i\x\l`

Returns: none (Ok/Err only)

```python
dev.io.modbus.termination() -> Result
```
```c
ow_status ow_io_modbus_termination(ow_device* dev);
```
```rust
dev.io().modbus().termination() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.termination()   # check dev.ok
```

## bias5v_pin13

Bias 5V Pin 13. When on, DB15 pin 13 sources 5 V while Modbus runs: the supply for bus bias resistors (4.7 kOhm from pin 13 to pin 4 = A, 4.7 kOhm from pin 12 = B to pin 8 = GND). Off (the default), and whenever Modbus is off or waiting, pin 13 is high impedance and never driven low

Bias holds an idle bus at a defined level (A above B) so receivers do not read noise between frames. Modbus drives both levels while it transmits, so bias only matters when nobody does.
With the 4.7 kOhm harness the idle level is about +2.6 V with termination off; with a 120 ohm termination it collapses to 30..60 mV, which is undefined - use a 450..650 ohm bias pair on a terminated bus.
Switch this on at exactly one node.
Wiring: DB15 pin 4 is the transceiver's non-inverting A line = Modbus D1, which many devices label B or D+; pin 12 is D0. If a device stays silent, swap A and B.

Wire command: `i\x\b`

Returns: none (Ok/Err only)

```python
dev.io.modbus.bias5v_pin13() -> Result
```
```c
ow_status ow_io_modbus_bias5v_pin13(ow_device* dev);
```
```rust
dev.io().modbus().bias5v_pin13() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.bias5v_pin13()   # check dev.ok
```

## modbus_tcp

Modbus TCP. Modbus TCP server / gateway on port 502, bound on every network interface (USB network, T1S, T1L), up to 2 clients. Units 255, 0 and this board's Address are answered from its slave table; other units are forwarded to the RS-485 bus when Modbus runs as master. Off by default

Lets a Modbus TCP client (SCADA, pymodbus, ...) reach this board at its USB, T1S or T1L address, port 502.
Unit 255, 0 or this board's Address reads and writes the slave table, even with Modbus Enable off.
Other units go out on the RS-485 bus only with Modbus enabled as master: exception 0A when it is not, 0B when the slave does not answer.

Wire command: `i\x\i`

Returns: none (Ok/Err only)

```python
dev.io.modbus.modbus_tcp() -> Result
```
```c
ow_status ow_io_modbus_modbus_tcp(ow_device* dev);
```
```rust
dev.io().modbus().modbus_tcp() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.modbus.modbus_tcp()   # check dev.ok
```

## Events

Spontaneous frames this menu emits (not command responses). Text events arrive as `[*<id> ...]` frames (Python: `Transport.events`; C: `ow_poll_text_event`; Rust: `poll_event` -> `Event::Text`); binary events use the binary API below. The on-device rthon and WASM bindings do not receive event streams; menus that expose a polled receive command (for example `receive_canfd`) are the on-device path.

### `modbus` (text)

A Modbus frame or slave write (Events v on). src rx = a frame from another node, tx = this board's own frame as its receiver heard it (mode 2), wr = a write this slave applied. rx/tx: kind req, rsp, exc or err, then the start and end time on the wire in microseconds since boot and the whole frame incl. CRC; the final 0/1 is 1 when the CRC is valid and the framing clean. wr: kind c (coils) or h (holding registers), then the start address and the count and the values now in the table; the final value is 1 when the write was addressed to this unit, 0 for a broadcast

| Payload field | Wire type |
|---|---|
| src | string |
| kind | string |
| start_us_or_addr | decU64 |
| end_us_or_count | decU64 |
| data_bytes | hexbytes |
