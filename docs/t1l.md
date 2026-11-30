# Ethernet 10BaseT1L

`dev.io.t1l` - wire path `i\t` - generated from `fwMenuT1L`.

## t1l_status

Status. Prints one line of key=value T1L engine status: state link sqi mse phyid prot t1lTx t1lTxDrop t1lRx t1lRxDrop spiErr faults lastErr rxCrc rxDropFull, then diagnostic keys, then bridge (1 while the NCM<->T1L bridge forwards). sqi is 0..7 (7 best, -1 without link); phyid reads 0283BC91 on a live ADIN1110; prot is the CONFIG0.PROTE strap; rxCrc/rxDropFull are the chip's own MAC counters. Wire-parseable, append-only

Wire command: `i\t\s`

Returns: status (string)

```python
dev.io.t1l.t1l_status() -> Result
```
```c
ow_status ow_io_t1l_t1l_status(ow_device* dev, char* status, size_t status_cap);
```
```rust
dev.io().t1l().t1l_status() -> Result<String, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.t1l.t1l_status()   # returns value; check dev.ok
```

## t1l_link_status

Link Status. Reports the T1L link (up while running with the PHY linked), the engine state name, the signal quality index (0..7, -1 without link) and whether the NCM<->T1L bridge is on

Wire command: `i\t\k`

Returns: info (string)

```python
dev.io.t1l.t1l_link_status() -> Result
```
```c
ow_status ow_io_t1l_t1l_link_status(ow_device* dev, char* info, size_t info_cap);
```
```rust
dev.io().t1l().t1l_link_status() -> Result<String, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.t1l.t1l_link_status()   # returns value; check dev.ok
```

## t1l_reinit

Reinit PHY. Requests a full reinit: reset pulse, identity check and configuration with the current 2.4 V and Role settings. Also clears the fault retry budget. Needs Enable on; bring-up still waits for the IO-header rail (zone 6)

Requires power zone 6 (FPGA). See [Errors](errors.md).

Wire command: `i\t\i`

Returns: none (Ok/Err only)

```python
dev.io.t1l.t1l_reinit() -> Result
```
```c
ow_status ow_io_t1l_t1l_reinit(ow_device* dev);
```
```rust
dev.io().t1l().t1l_reinit() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.t1l.t1l_reinit()   # check dev.ok
```

## t1l_clear_counters

Clear Counters. Zeros the T1L TX/RX/drop/error counters. The engine state, link and the chip's own MAC counters are unaffected

Wire command: `i\t\c`

Returns: none (Ok/Err only)

```python
dev.io.t1l.t1l_clear_counters() -> Result
```
```c
ow_status ow_io_t1l_t1l_clear_counters(ow_device* dev);
```
```rust
dev.io().t1l().t1l_clear_counters() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.t1l.t1l_clear_counters()   # check dev.ok
```

## t1l_register_read

Register Read. Reads one 32-bit ADIN1110 register over the OPEN Alliance SPI protocol: MMS 0 is control/status (PHYID at 1, CONFIG0 at 4, STATUS0 at 8), MMS 1 the MAC (statistics counters at A0..AD). Requires the part to be configured or running

Requires power zone 6 (FPGA). See [Errors](errors.md).

Wire command: `i\t\g`

| Arg | Wire type |
|---|---|
| mms | hex8 |
| address | hex16 |

Returns: value (hex32)

```python
dev.io.t1l.t1l_register_read(mms: int, address: int) -> Result
```
```c
ow_status ow_io_t1l_t1l_register_read(ow_device* dev, uint8_t mms, uint32_t address, uint32_t* value);
```
```rust
dev.io().t1l().t1l_register_read(mms: u8, address: u32) -> Result<u32, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.t1l.t1l_register_read(mms, address)   # returns value; check dev.ok
```

## t1l_phy_read

PHY Read. Reads one 16-bit PHY register through the ADIN1110's clause-45 MDIO bridge: device 1 PMA/PMD, 3 PCS, 7 autonegotiation, 1E vendor. Requires the part to be configured or running

Requires power zone 6 (FPGA). See [Errors](errors.md).

Wire command: `i\t\r`

| Arg | Wire type |
|---|---|
| device | hex8 |
| register | hex16 |

Returns: value (hex16)

```python
dev.io.t1l.t1l_phy_read(device: int, register: int) -> Result
```
```c
ow_status ow_io_t1l_t1l_phy_read(ow_device* dev, uint8_t device, uint32_t register_, uint32_t* value);
```
```rust
dev.io().t1l().t1l_phy_read(device: u8, register: u32) -> Result<u32, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.t1l.t1l_phy_read(device, register)   # returns value; check dev.ok
```

## t1l_phy_write

PHY Write. Writes one 16-bit PHY register through the clause-45 MDIO bridge and reads it back. A development escape hatch: it can drop the link; Reinit returns to the configured state

Requires power zone 6 (FPGA). See [Errors](errors.md).

Wire command: `i\t\w`

| Arg | Wire type |
|---|---|
| device | hex8 |
| register | hex16 |
| value | hex16 |

Returns: readback (hex16)

```python
dev.io.t1l.t1l_phy_write(device: int, register: int, value: int) -> Result
```
```c
ow_status ow_io_t1l_t1l_phy_write(ow_device* dev, uint8_t device, uint32_t register_, uint32_t value, uint32_t* readback);
```
```rust
dev.io().t1l().t1l_phy_write(device: u8, register: u32, value: u32) -> Result<u32, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.t1l.t1l_phy_write(device, register, value)   # returns value; check dev.ok
```

## t1l_loopback_test

Loopback Test. Puts the PHY in PMA local loopback, sends recognizable test frames (sizes cycling 60..1514) through the normal SPI data path and checks each comes back byte for byte, then reinitializes. Needs no cable, and the pair must be quiet: a running link partner keeps the loopback from training (disable or unplug it first). Drops any live link for about a second

Requires power zone 6 (FPGA). See [Errors](errors.md).

Wire command: `i\t\l`

| Arg | Wire type |
|---|---|
| frames | dec |

Returns: result (string)

```python
dev.io.t1l.t1l_loopback_test(frames: int) -> Result
```
```c
ow_status ow_io_t1l_t1l_loopback_test(ow_device* dev, int32_t frames, char* result, size_t result_cap);
```
```rust
dev.io().t1l().t1l_loopback_test(frames: i32) -> Result<String, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.t1l.t1l_loopback_test(frames)   # returns value; check dev.ok
```

## t1l_send_test_frames

Send Test Frames. Sends broadcast test frames (EtherType 0x88B5, payload 'FreeWili T1L test' + sequence number + a byte pattern up to Size) onto the T1L wire, paced by the engine's TX credits; the link partner's t1lRx counter shows them

Requires power zone 6 (FPGA). See [Errors](errors.md).

Wire command: `i\t\x`

| Arg | Wire type |
|---|---|
| count | dec |
| size | dec |

Returns: result (string)

```python
dev.io.t1l.t1l_send_test_frames(count: int, size: int) -> Result
```
```c
ow_status ow_io_t1l_t1l_send_test_frames(ow_device* dev, int32_t count, int32_t size, char* result, size_t result_cap);
```
```rust
dev.io().t1l().t1l_send_test_frames(count: i32, size: i32) -> Result<String, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.t1l.t1l_send_test_frames(count, size)   # returns value; check dev.ok
```

## enable

Enable. When on, the T1L engine brings the ADIN1110 up whenever the IO-header rail is powered and keeps it serviced; when off, the part is held in reset and the header pins are released. On a FreeWili 2 with no Orca fitted the engine gives up quietly after its retries

Wire command: `i\t\e`

Returns: none (Ok/Err only)

```python
dev.io.t1l.enable() -> Result
```
```c
ow_status ow_io_t1l_enable(ow_device* dev);
```
```rust
dev.io().t1l().enable() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.t1l.enable()   # check dev.ok
```

## high_amplitude

High Amplitude. When on, autonegotiation advertises and requests the 2.4 Vpp transmit level (longer reach; used only if the link partner is 2.4 V capable too). Off runs the standard 1.0 Vpp level. Applied by a reinit

Wire command: `i\t\v`

Returns: none (Ok/Err only)

```python
dev.io.t1l.high_amplitude() -> Result
```
```c
ow_status ow_io_t1l_high_amplitude(ow_device* dev);
```
```rust
dev.io().t1l().high_amplitude() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.t1l.high_amplitude()   # check dev.ok
```

## role

Role. Leader/follower preference advertised in autonegotiation: auto keeps the PHY's default, leader or follower states a preference (a link still forms when both ends prefer the same role). Applied by a reinit

Wire command: `i\t\m`

| Arg | Wire type |
|---|---|
| value |  |

Returns: none (Ok/Err only)

```python
dev.io.t1l.role(value: int) -> Result
```
```c
ow_status ow_io_t1l_role(ow_device* dev, int32_t value);
```
```rust
dev.io().t1l().role(value: i32) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.t1l.role(value)   # check dev.ok
```

## bridge

Bridge. When on, host USB network adapter (NCM) frames forward to the T1L wire and T1L frames forward to the host (the board's own TCP/IP on the USB adapter and on T1L steps aside), and the host adapter's link mirrors the T1L link. One bridge at a time: turning this on turns the 10BaseT1S menu's Bridge off. Needs Enable on. Always off after a reboot

Requires power zone 6 (FPGA). See [Errors](errors.md).

Wire command: `i\t\b`

Returns: none (Ok/Err only)

```python
dev.io.t1l.bridge() -> Result
```
```c
ow_status ow_io_t1l_bridge(ow_device* dev);
```
```rust
dev.io().t1l().bridge() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.io.t1l.bridge()   # check dev.ok
```
