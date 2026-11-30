# FPGA

`dev.hardware.fpga` - wire path `h\f` - generated from `fwMenuFPGA`.

## load_design

Load Design. Load a custom FPGA design from a .fwfpga container: directions are set from the container header before programming, the design's ID block must match it, then the outputs are armed

Requires power zone 6 (FPGA). See [Errors](errors.md).

Loads a .fwfpga container (bitstream + IO-direction metadata) into the iCE40. A bare .bin is refused. Sequence: disarm the running design, RP2350 header pins to input, level-shifter directions from the container's IO profile, CRESET, stream the bitstream (CRC checked), wait for CDONE, read the fabric ID block at 0x70 and require it to match the header, write IO_ARM (0x0F) = 1, then set the RP2350 side per profile. Any failure restores the stock gateware and the reply is a failure with the failed check named. Requires power zone 6. See Also: t (Restore Stock), s (Status).

Wire command: `h\f\l`

| Arg | Wire type |
|---|---|
| path | string |

Returns: id (decU32), version (decU32), cdone (bool), loadms (decU32)

```python
dev.hardware.fpga.load_design(path: str) -> Result
```
```c
ow_status ow_hardware_fpga_load_design(ow_device* dev, const char* path, int32_t* id, int32_t* version, bool* cdone, int32_t* loadms);
```
```rust
dev.hardware().fpga().load_design(path: &str) -> Result<(i32, i32, bool, i32), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.hardware.fpga.load_design(path)   # returns value; check dev.ok
```

## restore_stock

Restore Stock. Disarm any custom design and reload the gateware bundled in this firmware, then re-apply the stock IO-direction settings

Requires power zone 6 (FPGA). See [Errors](errors.md).

Returns the FPGA to the image embedded in the firmware (the same one loaded at boot) and re-applies the IO-direction and I2C pull-up settings from the Settings menus. Safe to call at any time; also what every load failure falls back to. Requires power zone 6.

Wire command: `h\f\t`

Returns: none (Ok/Err only)

```python
dev.hardware.fpga.restore_stock() -> Result
```
```c
ow_status ow_hardware_fpga_restore_stock(ow_device* dev);
```
```rust
dev.hardware().fpga().restore_stock() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.hardware.fpga.restore_stock()   # check dev.ok
```

## status

Status. Report which gateware is loaded (stock|file|nvcm|none), whether a custom design is armed, live CDONE, design id/version/capabilities, FPGA clock, the packed IO profile, design name, last load time and the last error token

Space-separated fields, appended-to only: source armed cdone id version caps clockhz profile name loadms error. 'profile' is the 10-signal x 3-bit packed IO profile (signal order spi_miso spi_cs spi_sclk spi_mosi uart_tx uart_rx uart_cts uart_rts gpio26 gpio27; modes 0 PASS_OUT 1 PASS_IN 2 FPGA_OUT 3 FPGA_IN 4 LINK_RP2F 5 LINK_F2RP 6 OFF). 'error' is '-' when the last operation succeeded. 'contention' is '-' when the self-checks are clean, else the first finding: rp:<signal> (an RP2350 output reads the other level), fabric:<signal> (shell register 0x0D/0x0E: an FPGA_OUT pad is fought at the header), prearm:<signal> (an inner net was driven before IO_ARM; the load was refused).

Wire command: `h\f\s`

Returns: source (string), armed (bool), cdone (bool), id (decU32), version (decU32), caps (hexU32), clockhz (decU32), profile (hexU32), name (string), loadms (decU32), error (string), contention (string)

```python
dev.hardware.fpga.status() -> Result
```
```c
ow_status ow_hardware_fpga_status(ow_device* dev, char* source, size_t source_cap, bool* armed, bool* cdone, int32_t* id, int32_t* version, uint32_t* caps, int32_t* clockhz, uint32_t* profile, char* name, size_t name_cap, int32_t* loadms, char* error, size_t error_cap, char* contention, size_t contention_cap);
```
```rust
dev.hardware().fpga().status() -> Result<(String, bool, bool, i32, i32, u32, i32, u32, String, i32, String, String), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.hardware.fpga.status()   # returns value; check dev.ok
```

## read_register

Read Register. Read count bytes from the FPGA register bus starting at addr, inside an IO_CONFIG_EN window

Requires power zone 6 (FPGA). See [Errors](errors.md).

Reads the fw_spi_slave register bus (SPI1 to the FPGA while IO_CONFIG_EN is high). Addresses auto-increment per byte except the stream FIFO window (0x60-0x61) which holds. The ID block is 16 bytes at 0x70. Count 1-64. Requires power zone 6.

Wire command: `h\f\r`

| Arg | Wire type |
|---|---|
| addr | hex8 |
| count | decS32 |

Returns: data (hexbytes)

```python
dev.hardware.fpga.read_register(addr: int, count: int) -> Result
```
```c
ow_status ow_hardware_fpga_read_register(ow_device* dev, uint8_t addr, int32_t count, uint8_t* data, size_t data_cap, size_t* data_len);
```
```rust
dev.hardware().fpga().read_register(addr: u8, count: i32) -> Result<Vec<u8>, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.hardware.fpga.read_register(addr, count)   # returns value; check dev.ok
```

## write_register

Write Register. Write bytes to the FPGA register bus starting at addr, inside an IO_CONFIG_EN window

Requires power zone 6 (FPGA). See [Errors](errors.md).

Writes the fw_spi_slave register bus. User designs own 0x10-0x5F; 0x0F is IO_ARM (do not clear it by hand while a design is driving pins unless you mean to tri-state them). Up to 64 bytes. Requires power zone 6.

Wire command: `h\f\w`

| Arg | Wire type |
|---|---|
| addr | hex8 |
| data | hexbytes |

Returns: none (Ok/Err only)

```python
dev.hardware.fpga.write_register(addr: int, data: bytes | bytearray) -> Result
```
```c
ow_status ow_hardware_fpga_write_register(ow_device* dev, uint8_t addr, const uint8_t* data, size_t data_len);
```
```rust
dev.hardware().fpga().write_register(addr: u8, data: &[u8]) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.hardware.fpga.write_register(addr, data)   # check dev.ok
```

## stream_read

Stream Read. Burst-read count bytes from the fw2_shell stream FIFO (register 0x61, hold-address) and return them as hex

Requires power zone 6 (FPGA). See [Errors](errors.md).

Pulls up to 256 bytes per call from the armed design's FPGA->RP2350 FIFO. Fails if no design with the STREAM capability is armed. Requires power zone 6.

Wire command: `h\f\x`

| Arg | Wire type |
|---|---|
| count | decS32 |

Returns: data (hexbytes)

```python
dev.hardware.fpga.stream_read(count: int) -> Result
```
```c
ow_status ow_hardware_fpga_stream_read(ow_device* dev, int32_t count, uint8_t* data, size_t data_cap, size_t* data_len);
```
```rust
dev.hardware().fpga().stream_read(count: i32) -> Result<Vec<u8>, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.hardware.fpga.stream_read(count)   # returns value; check dev.ok
```

## capture_to_file

Capture Stream To File. Pull count bytes from the armed design's stream FIFO in 256-byte hold-address bursts and write them to a file on the SD card; fetch it with the file-system send-to-PC command

Requires power zone 6 (FPGA). See [Errors](errors.md).

Binary transport for the stream FIFO: the console hex path (x) tops out around a few KB/s, so larger captures go to a file. Count 1..1048576. The design must be armed with the STREAM capability. Reply is the bytes written and the elapsed milliseconds (fabric + SD write). Requires power zone 6.

Wire command: `h\f\c`

| Arg | Wire type |
|---|---|
| count | decS32 |
| path | string |

Returns: bytes (decU32), ms (decU32)

```python
dev.hardware.fpga.capture_to_file(count: int, path: str) -> Result
```
```c
ow_status ow_hardware_fpga_capture_to_file(ow_device* dev, int32_t count, const char* path, int32_t* bytes, int32_t* ms);
```
```rust
dev.hardware().fpga().capture_to_file(count: i32, path: &str) -> Result<(i32, i32), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.hardware.fpga.capture_to_file(count, path)   # returns value; check dev.ok
```

## pio_link_capture

PIO Link Capture. T2 parallel link: PIO1 samples GPIO8-15 on every rising edge of GPIO26 (the armed design drives both over the inner nets), DMA into PSRAM, then write the bytes to a file on the SD card

Requires power zone 6 (FPGA). See [Errors](errors.md).

Requires an armed design with the PIO_LINK capability (profile LINK_F2RP on the eight shifter signals and GPIO26). Count 1..262144 (PSRAM staging). Refused while the logic analyzer or serial LEDs hold PIO1. Reply: bytes captured and the capture time in ms (DMA only, SD write excluded). Requires power zone 6.

Wire command: `h\f\p`

| Arg | Wire type |
|---|---|
| count | decS32 |
| path | string |

Returns: bytes (decU32), ms (decU32)

```python
dev.hardware.fpga.pio_link_capture(count: int, path: str) -> Result
```
```c
ow_status ow_hardware_fpga_pio_link_capture(ow_device* dev, int32_t count, const char* path, int32_t* bytes, int32_t* ms);
```
```rust
dev.hardware().fpga().pio_link_capture(count: i32, path: &str) -> Result<(i32, i32), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.hardware.fpga.pio_link_capture(count, path)   # returns value; check dev.ok
```

## link_stream

Link Stream. RP2350-clocked PIO link with lossless back-pressure: capture a continuous FPGA->RP2350 stream to a file, or send a counter pattern RP2350->FPGA, depending on the armed design's profile

Requires power zone 6 (FPGA). See [Errors](errors.md).

The RP2350 PIO drives the link clock on GPIO26 and stops it whenever its buffers are full (capture) or empty (send), so no byte is ever lost. Capture: data pins LINK_F2RP, bytes go to the file in one unbroken stream (two 16 KB SRAM halves, the SD write of one overlaps the fill of the other). Send: data pins LINK_RP2F, a repeating 00..FF counter is clocked out and the design checks it. Needs an armed design with the PIO_LINK capability and GPIO26 LINK_RP2F; refused while the logic analyzer or serial LEDs hold PIO1. Reply: bytes and total milliseconds. Requires power zone 6.

Wire command: `h\f\k`

| Arg | Wire type |
|---|---|
| count | decS32 |
| path | string |
| div | decS32 |

Returns: bytes (decU32), ms (decU32)

```python
dev.hardware.fpga.link_stream(count: int, path: str, div: int) -> Result
```
```c
ow_status ow_hardware_fpga_link_stream(ow_device* dev, int32_t count, const char* path, int32_t div, int32_t* bytes, int32_t* ms);
```
```rust
dev.hardware().fpga().link_stream(count: i32, path: &str, div: i32) -> Result<(i32, i32), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.hardware.fpga.link_stream(count, path, div)   # returns value; check dev.ok
```
