# I2C Functions

`dev.io.i2c` - wire path `i\i` - generated from `fwMenuI2C`.

## i2c_write

Write. Writes data bytes to a register of an I2C device

Requires power zone 6 (FPGA). See [Errors](errors.md).

##### Write

Writes bytes to a register of an I2C device on the breakout bus (SDA 16 / SCL 17).

###### Usage
```
w 50 00 DE AD
```
Writes DE AD to register 0x00 of the device at address 0x50.

###### Arguments
- `address` - 7-bit device address, two hex digits.
- `register` - register index, two hex digits.
- `dataBytes` - zero or more data bytes, two hex digits each.

###### Behavior
- Every value is a two-digit hex group without a 0x prefix; anything else answers Invalid.
- Answers Failed when no device acknowledges.
- Needs the FPGA power zone.

Wire command: `i\i\w`

| Arg | Wire type |
|---|---|
| address | hex8 |
| register | hex8 |
| data_bytes | hexbytes |

Returns: none (Ok/Err only)

```python
dev.io.i2c.i2c_write(address: int, register: int, data_bytes: bytes | bytearray) -> Result
```
```c
ow_status ow_io_i2c_i2c_write(ow_device* dev, uint8_t address, uint8_t register_, const uint8_t* data_bytes, size_t data_bytes_len);
```
```rust
dev.io().i2c().i2c_write(address: u8, register: u8, data_bytes: &[u8]) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.i2c.i2c_write(address, register, data_bytes)   # check dev.ok
```

## i2c_read

Read. Reads data bytes from a register of an I2C device

Requires power zone 6 (FPGA). See [Errors](errors.md).

##### Read

Reads bytes from a register of an I2C device on the breakout bus (SDA 16 / SCL 17).

###### Usage
```
r 50 00 4
```
Reads 4 bytes starting at register 0x00 of the device at address 0x50.

###### Arguments
- `address` - 7-bit device address in hex.
- `register` - register index in hex.
- `length` - number of bytes to read, decimal, 1 to 256.

###### Behavior
- Returns the bytes read as hex. An empty reply with a failed status means no device acknowledged.
- A length outside 1 to 256 answers Invalid.
- Needs the FPGA power zone.

Wire command: `i\i\r`

| Arg | Wire type |
|---|---|
| address | hex8 |
| register | hex8 |
| length | decS32 |

Returns: i2c_response (hexbytes)

```python
dev.io.i2c.i2c_read(address: int, register: int, length: int) -> Result
```
```c
ow_status ow_io_i2c_i2c_read(ow_device* dev, uint8_t address, uint8_t register_, int32_t length, uint8_t* i2c_response, size_t i2c_response_cap, size_t* i2c_response_len);
```
```rust
dev.io().i2c().i2c_read(address: u8, register: u8, length: i32) -> Result<Vec<u8>, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.i2c.i2c_read(address, register, length)   # returns value; check dev.ok
```

## i2c_poll

Poll. Tests all addresses for I2C Response

Requires power zone 6 (FPGA). See [Errors](errors.md).

##### Poll

Probes every 7-bit address on the breakout bus (SDA 16 / SCL 17) and lists the ones that acknowledge.

###### Usage
```
p
```

###### Returns
- `count` - how many addresses acknowledged.
- `addresses` - those addresses in hex, lowest first; absent when count is 0.

###### Behavior
- Needs the FPGA power zone.

Wire command: `i\i\p`

Returns: count (decS32), addresses (hexbytes)

```python
dev.io.i2c.i2c_poll() -> Result
```
```c
ow_status ow_io_i2c_i2c_poll(ow_device* dev, int32_t* count, uint8_t* addresses, size_t addresses_cap, size_t* addresses_len);
```
```rust
dev.io().i2c().i2c_poll() -> Result<(i32, Vec<u8>), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.i2c.i2c_poll()   # returns value; check dev.ok
```

## i2c_slave_enable

I2C Slave Enable. Enables I2C slave mode at the given 7-bit address; 0 disables

Requires power zone 6 (FPGA). See [Errors](errors.md).

##### I2C Slave Enable

Turns this device into an I2C slave on the breakout bus (SDA 16 / SCL 17) at the given 7-bit address, backed by a 256-byte register file with auto-incrementing pointer semantics.

###### Usage
```
e 17
e 0
```
`e 17` enables slave mode at address 0x17; `e 0` disables it and returns the bus to master mode using the current I2C settings.

###### Behavior
- While slave mode is active the master items (Write, Read, Poll) report Failed.
- Master writes received by the slave are streamed as `i2cslv` events (`register` followed by the data bytes).
- Seed the register file with **Set I2C Slave Data** (`l`).

###### Arguments
- `address` — 7-bit slave address in hex; `0` disables slave mode.

Wire command: `i\i\e`

| Arg | Wire type |
|---|---|
| address | hex8 |

Returns: none (Ok/Err only)

```python
dev.io.i2c.i2c_slave_enable(address: int) -> Result
```
```c
ow_status ow_io_i2c_i2c_slave_enable(ow_device* dev, uint8_t address);
```
```rust
dev.io().i2c().i2c_slave_enable(address: u8) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.i2c.i2c_slave_enable(address)   # check dev.ok
```

## i2c_slave_set_data

Set I2C Slave Data. Writes bytes into the I2C slave register file

Requires power zone 6 (FPGA). See [Errors](errors.md).

##### Set I2C Slave Data

Seeds the I2C slave register file: the first byte is the starting register index, the rest are data bytes stored from there.

###### Usage
```
l 00 DE AD BE EF
```
Stores DE AD BE EF at registers 0x00-0x03.

###### Behavior
- Works whether or not slave mode is currently enabled; the register file persists across enable/disable.
- Bounds-checked against the 256-byte register file.

###### Arguments
- `dataBytes` — register index followed by one or more data bytes, all hex.

Wire command: `i\i\l`

| Arg | Wire type |
|---|---|
| data_bytes | hexbytes |

Returns: none (Ok/Err only)

```python
dev.io.i2c.i2c_slave_set_data(data_bytes: bytes | bytearray) -> Result
```
```c
ow_status ow_io_i2c_i2c_slave_set_data(ow_device* dev, const uint8_t* data_bytes, size_t data_bytes_len);
```
```rust
dev.io().i2c().i2c_slave_set_data(data_bytes: &[u8]) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.i2c.i2c_slave_set_data(data_bytes)   # check dev.ok
```

## Events

Spontaneous frames this menu emits (not command responses). Text events arrive as `[*<id> ...]` frames (Python: `Transport.events`; C: `ow_poll_text_event`; Rust: `poll_event` -> `Event::Text`); binary events use the binary API below. The on-device rthon and WASM bindings do not receive event streams; menus that expose a polled receive command (for example `receive_canfd`) are the on-device path.

### `i2cmon` (text)

I2C monitor captured bytes

| Payload field | Wire type |
|---|---|
| data_bytes | hexbytes |

### `i2cslv` (text)

I2C slave received master write (register, data bytes)

| Payload field | Wire type |
|---|---|
| data_bytes | hexbytes |

## Sub-menus

- [I2C Settings](i2c_settings.md) - `dev.io.i2c.settings`
