# RFID Functions

`dev.wireless.rfid` - wire path `w\p` - generated from `fwMenuRFID`.

## enable_reader

Enable Reader. Start or stop the 125 kHz carrier and tag reader

Requires power zone 13 (NFC/RFID). See [Errors](errors.md).

#### Enable Reader

Turns the 125 kHz reader on or off.

```
r 1
r 0
```

`r 1` starts the reader and prints `RFID reader enabled`. `r 0` stops it, along with tag streaming and any continuous search. Start the reader before reading or writing a card; `t`, `l`, `p`, `f`, `b`, `v`, `w`, `x` and the scope commands print `Reader is not running. Run 'r 1' first.` otherwise.

The RFID panel uses the same reader. Closing the panel stops a reader the panel started, but a reader you started with `r 1` keeps running.

If the reader does not start, the console prints the reason. Check that the RFID board is seated, then try `r 0` followed by `r 1`. `g` shows the reader state.


Wire command: `w\p\r`

| Arg | Wire type |
|---|---|
| enable | dec |

Returns: none (Ok/Err only)

```python
dev.wireless.rfid.enable_reader(enable: int) -> Result
```
```c
ow_status ow_wireless_rfid_enable_reader(ow_device* dev, int32_t enable);
```
```rust
dev.wireless().rfid().enable_reader(enable: i32) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.enable_reader(enable)   # check dev.ok
```

## get_status

Get Status. What the reader is doing, the card on the pad (or the one that left), and the measured field

#### Get Status

What the reader is doing, which card it has, and the field it measures at the antenna.

```
g
```

```
=== RFID Status ===
Reader:  on
Card:    Indala  FC 203  CN 36922  id A0000000A7A0E2E1
Field:   125.0 kHz
```

##### Reader

- `off` - the reader is stopped (`r 0`); nothing is read.
- `starting` - the reader is settling; it reads once this clears.
- `on` - reading.
- `on, but no carrier at the antenna - check the RFID board` - the reader is running but no 125 kHz field is measured at the antenna: the RFID board is unseated, the coil is dead, or the field is not reaching it.
- `fault - no field` - the reader sees no signal from the coil: check that the RFID board is seated and its coil connected. It recovers on its own once the signal is there.
- `fault - did not start` - run `r 0`, then `r 1`.

##### Emulating

While the board emulates a card (console `u` or the panel), `g` adds an `Emulating:` line with the format and mode and skips the card search; the reader is suspended until `u off`.

##### Card

The card on the pad: its format, the facility code and card number when the format has them, and the id. An EM4100 has an id only. `no card` when none has been read since the reader started; `card removed (...)` names the last card after it left.

Some card types are only noticed while the search runs. When the search is stopped and no card is being read, `g` runs it for up to a second first, so the answer covers every card type and notices a card that was taken away.

##### Field

The carrier frequency measured at the antenna. A card on the pad moves it slightly. `not measured` while the reader is off or no clean measurement exists yet.

If the display does not answer, `g` prints a STALE warning and reports a failure.

##### For scripts

The reply fields are `reader` (0 off, 1 starting, 2 on, 3 fault no field, 4 fault did not start), `card` (0 none, 1 on the pad, 2 removed), `format`, `fc_cn` (1 when `facility` and `card_number` are valid), `facility`, `card_number`, `field_hz` (0 when not measured) and `id`.


Wire command: `w\p\g`

Returns: reader (dec), card (dec), format (dec), fc_cn (dec), facility (decU32), card_number (decU32), field_hz (decU32), id (hexbytes)

```python
dev.wireless.rfid.get_status() -> Result
```
```c
ow_status ow_wireless_rfid_get_status(ow_device* dev, int32_t* reader, int32_t* card, int32_t* format, int32_t* fc_cn, int32_t* facility, int32_t* card_number, int32_t* field_hz, uint8_t* id, size_t id_cap, size_t* id_len);
```
```rust
dev.wireless().rfid().get_status() -> Result<(i32, i32, i32, i32, i32, i32, i32, Vec<u8>), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.get_status()   # returns value; check dev.ok
```

## read_tag

Read Tag. Block until one tag is decoded or the timeout expires

Requires power zone 13 (NFC/RFID). See [Errors](errors.md).

#### Read Tag

Waits for one card and prints its format, modulation and id.

```
t
t 5000
```

The optional argument is how long to wait, in milliseconds (default 2000). The reader must be running (`r 1`). The command prints `Tag: <format> / <modulation>  ID=<hex>` when a card is read, or `No tag read within <n> ms` when none is.

A card already on the antenna is read again, so you do not have to lift it first. Use `l` for the facility code and card number, and for a read that must be confirmed twice.

##### For scripts

The reply fields are `format`, `modulation` (0 ASK, 1 PSK, 2 FSK, 3 baseband) and `id`.


Wire command: `w\p\t`

| Arg | Wire type |
|---|---|
| timeout_ms | dec |

Returns: format (dec), modulation (dec), id (hexbytes)

```python
dev.wireless.rfid.read_tag(timeout_ms: int) -> Result
```
```c
ow_status ow_wireless_rfid_read_tag(ow_device* dev, int32_t timeout_ms, int32_t* format, int32_t* modulation, uint8_t* id, size_t id_cap, size_t* id_len);
```
```rust
dev.wireless().rfid().read_tag(timeout_ms: i32) -> Result<(i32, i32, Vec<u8>), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.read_tag(timeout_ms)   # returns value; check dev.ok
```

## stream_tags

Stream Tags. Push each decoded tag to the host as an event

Requires power zone 13 (NFC/RFID). See [Errors](errors.md).

#### Stream Tags

Sends each card the reader decodes to the host as an event, so a script does not have to poll.

```
s 1
s 0
```

`s 1` starts the stream and `s 0` stops it. Events flow only while the reader is running (`r 1`) and carry the format, the facility code and card number when the format has them, and the id. When many cards arrive at once, delivery is spread over several passes.


Wire command: `w\p\s`

| Arg | Wire type |
|---|---|
| enable | dec |

Returns: none (Ok/Err only)

```python
dev.wireless.rfid.stream_tags(enable: int) -> Result
```
```c
ow_status ow_wireless_rfid_stream_tags(ow_device* dev, int32_t enable);
```
```rust
dev.wireless().rfid().stream_tags(enable: i32) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.stream_tags(enable)   # check dev.ok
```

## clear_stats

Clear Stats. Cycle the field and zero the frame and tag counters

#### Clear Stats

Restarts the reader field and zeroes the frame and tag counters.

```
c
```

This is a full restart of the field, not only a counter reset: it is the same as `r 0` followed by `r 1` in one command. Use it to bring a card out of block-reading mode after `b`, `v`, `w` or `x`, which leave the card repeating a block. The command prints `Counters cleared`.

The reader needs a moment to settle after the restart, so wait a second before `g`. If the reader was off, `c` leaves it off.


Wire command: `w\p\c`

Returns: none (Ok/Err only)

```python
dev.wireless.rfid.clear_stats() -> Result
```
```c
ow_status ow_wireless_rfid_clear_stats(ow_device* dev);
```
```rust
dev.wireless().rfid().clear_stats() -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.clear_stats()   # check dev.ok
```

## save_credential

Saved Credentials. Save, list, load, slot or compare a credential on the SD card

#### Saved Credentials

Keeps credentials on the SD card so a card can be written again later. Each credential is a small text file named `<name>.rfid` in the `/rfid/saved` folder.

```
y save <name>          keep the last card l read
y list                 list every saved credential
y list <name>          show one saved credential
y load <name> [force]  write a saved credential to the card on the antenna
y slot                 show the numbered slots
y slot <n> save        keep the last card l read in slot n
y slot <n> [force]     write slot n to the card
y diff <a> <b>         compare two saved credentials
y diff <a> pad         compare a saved credential with the card on the antenna
```

`y save` keeps only a card that `l` read and confirmed. If nothing has been read, or the last read was not confirmed, it says so and saves nothing; run `l` first. A name cannot contain a slash or backslash.

##### Writing back

`y load` and `y slot <n>` write EM4100, HID Prox and Indala credentials; other formats are refused. The reader must be running (`r 1`) and the card must be a blank or rewritable T5577. Read the result back with `l`.

Before writing, the command reads what is on the antenna. If a credential is already there, the write is refused and the card is named. Keep it with `l` then `y save <name>`, or repeat the command with `force` as the last word to overwrite it. If nothing can be read, the command warns and goes ahead, since a blank card and a card this reader cannot read look the same.

##### Slots

A slot is a saved credential with a reserved name: slot 0 is `slot0`, and so on. `y list slot3` shows one like any other saved credential.

##### Diff

`y diff` compares format, facility code and card number, marks each line `same` or `DIFFERS`, and ends with a one-line verdict.

##### Troubleshooting

- `Could not open ... for writing` - no SD card is detected, or a USB card reader is holding the card. The message says which.


Wire command: `w\p\y`

| Arg | Wire type |
|---|---|
| verb | string |
| name | string |
| option | string |

Returns: result (string)

```python
dev.wireless.rfid.save_credential(verb: str, name: str, option: str) -> Result
```
```c
ow_status ow_wireless_rfid_save_credential(ow_device* dev, const char* verb, const char* name, const char* option, char* result, size_t result_cap);
```
```rust
dev.wireless().rfid().save_credential(verb: &str, name: &str, option: &str) -> Result<String, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.save_credential(verb, name, option)   # returns value; check dev.ok
```

## wave_scope

Wave Scope. Dump the RFID wave (FSK tone, PSK phase, ASK envelope) and save the frame to SD as CSV

#### Wave Scope

Looks at the raw signal the reader sees, to work out why a card will not read. This is the console version of the panel's Wave view. Always give a word after `e`, for example `e status`.

```
e status               show the scope state
e arm                  capture the next card that reads (same as the panel's green button)
e live                 drop the capture and show the running signal again
e open                 give the scope a longer history for live FSK and PSK traces
e close                release that history and drop any capture
e fsk [csv] [count]    print the FSK tone trace
e psk [csv] [count]    print the PSK phase trace
e env [csv] [count]    print the ASK envelope
e save env|fsk|psk     save that trace to the SD card as a CSV file
```

The reader must be running (`r 1`) for `arm`, the trace commands and `save`. Results arrive as `rfid_wave` events, one line each.

##### Getting a trace

A captured trace needs no setup: run `e arm`, read a card, then print or save it. A live FSK or PSK trace needs `e open` first. `e env` shows the live envelope directly. Add `csv` for comma-separated output; `count` is how many samples to print (1 to 255).

##### Save

`e save` writes the same CSV file the panel's save writes, into the `/rfid` folder on the SD card. A capture is named for the card it read, such as `/rfid/hid-prox-fc50-cn1136.csv`; a live save is named with a timestamp. The file name is reported when the write finishes.


Wire command: `w\p\e`

| Arg | Wire type |
|---|---|
| verb | string |
| arg1 | string |
| arg2 | string |

Returns: none (Ok/Err only)

```python
dev.wireless.rfid.wave_scope(verb: str, arg1: str, arg2: str) -> Result
```
```c
ow_status ow_wireless_rfid_wave_scope(ow_device* dev, const char* verb, const char* arg1, const char* arg2);
```
```rust
dev.wireless().rfid().wave_scope(verb: &str, arg1: &str, arg2: &str) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.wave_scope(verb, arg1, arg2)   # check dev.ok
```

## write_tag

Write Tag. Write a T5577/T5557: one 32-bit block (read back), or a credential/EM4100/config via w <mode>

Requires power zone 13 (NFC/RFID). See [Errors](errors.md).

#### Write Tag

Writes to a T5577/T5557 card held on the antenna. One command with several forms.

```
w hid <facility> <card> [force]       make the card read as HID Prox
w indala <facility> <card> [force]    make the card read as Indala
w em4100 <10 hex digits> [force]      make the card read as EM4100
w clone [force]                       copy the last card l read
w <block 1-6> <hex> [password]        write one 32-bit block and check it
w config <preset> <confirm> [password]  change how the card talks (advanced)
```

For EM4100 the id can also be typed as five bytes separated by spaces, for example `w em4100 DE AD BE EF 42`. The reader must be running (`r 1`) and the card must be blank or rewritable.

##### Credentials and clone

`w hid`, `w indala`, `w em4100` and `w clone` set the card up to read as that credential. Read it back with `l` to confirm. The command reports how many blocks were written and whether the card's configuration was confirmed.

`w clone` copies the last card `l` read, at the size it was read. It prints which card it is about to copy; check that it is the one you meant. Indala 224 and EM4100 RF/32 cannot be cloned, and the command says so.

A card that already holds a credential is not overwritten unless you add `force`. Before writing, the command reads the card and tells you what is on it. Keep a card first with `l` then `y save <name>`.

##### One block

`w <block> <value>` writes one 32-bit block (1 to 6) and reads it back. The result is one of:

- `VERIFIED` - the block was read back holding the value written.
- `WRITTEN, UNVERIFIABLE` - the write was sent but no read could confirm it. This is not a failed write; run `b <block>` to look.
- `MISMATCH` - the block was read back holding a different value, even after retrying.
- `WRITE REFUSED` - nothing was sent.

Blocks 0 and 7 are refused here. Block 0 is the card's configuration, changed only with `w config`. Block 7 is the password; a password that is lost locks the card out of writing for good, so this firmware never writes it.

The optional password is the card's existing password. It is only accepted when the card is already in password mode, so a card without one is never reprogrammed by mistake. `w` never sets a password.

Use `x` to send a block without checking it.

##### Changing the card configuration

`w config` on its own lists the presets. Block 0 decides how the card talks, and a setting this reader cannot read looks like a dead card, so the command is guarded: it reads the card's current setting first and prints the exact `w config` line that puts it back, shows what it is about to write, refuses until you repeat it with the confirmation it prints, and reads the card again afterwards. `w config restore` puts back the setting read before the last change. If the card does not read back as expected, the command says so in capital letters and prints how to put it back.

##### For scripts

In scripts, the first argument is the block number or the mode word and the rest follow in order. For `w em4100`, pass the id as one 10-digit token. The reply fields are `mode` (0 block, 1 config, 2 hid, 3 indala, 4 clone, 5 em4100), `format`, `block`, `blocks`, `needed`, `wrote`, `read`, `word0` to `word3`, `result` (0 verified, 1 written but unverifiable, 2 mismatch, 3 refused), `status`, `reason` and `id`. The success flag only says the reply arrived; read `result` for the outcome.

The reply layout replaced an older two-field form at the same id, so callers of the old `write_tag()` binding must be updated.


Wire command: `w\p\w`

| Arg | Wire type |
|---|---|
| verb | string |
| arg1 | string |
| arg2 | string |
| arg3 | string |

Returns: mode (dec), format (dec), block (dec), blocks (dec), needed (dec), wrote (hex), read (hex), word0 (hex), word1 (hex), word2 (hex), word3 (hex), result (dec), status (dec), reason (dec), id (string)

```python
dev.wireless.rfid.write_tag(verb: str, arg1: str, arg2: str, arg3: str) -> Result
```
```c
ow_status ow_wireless_rfid_write_tag(ow_device* dev, const char* verb, const char* arg1, const char* arg2, const char* arg3, int32_t* mode, int32_t* format, int32_t* block, int32_t* blocks, int32_t* needed, uint32_t* wrote, uint32_t* read, uint32_t* word0, uint32_t* word1, uint32_t* word2, uint32_t* word3, int32_t* result, int32_t* status, int32_t* reason, char* id, size_t id_cap);
```
```rust
dev.wireless().rfid().write_tag(verb: &str, arg1: &str, arg2: &str, arg3: &str) -> Result<(i32, i32, i32, i32, i32, u32, u32, u32, u32, u32, u32, i32, i32, i32, String), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.write_tag(verb, arg1, arg2, arg3)   # returns value; check dev.ok
```

## write_tag_blind

Write Tag Blind. Transmit one write frame and check nothing

Requires power zone 13 (NFC/RFID). See [Errors](errors.md).

#### Write Tag Blind

Sends one block to a T5577/T5557 card and does not check it.

```
x <block 1-6> <hex>
x <block 1-6> <hex> <password>
```

Use it when you want to write and read as separate steps: run `x`, then `v` to confirm. The console prints `Blind write requested`; success means the write was sent, not that the card accepted it. The reader must be running (`r 1`). Blocks 0 and 7 are refused.

The optional password is the card's existing password, accepted only when the card is in password mode, the same as for `w`.


Wire command: `w\p\x`

| Arg | Wire type |
|---|---|
| block | dec |
| value | hex |
| password | string |

Returns: none (Ok/Err only)

```python
dev.wireless.rfid.write_tag_blind(block: int, value: int, password: str) -> Result
```
```c
ow_status ow_wireless_rfid_write_tag_blind(ow_device* dev, int32_t block, uint32_t value, const char* password);
```
```rust
dev.wireless().rfid().write_tag_blind(block: i32, value: u32, password: &str) -> Result<(), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.write_tag_blind(block, value, password)   # check dev.ok
```

## read_block

Read Block. Read one 32-bit block from a T5577/T5557 by direct access

Requires power zone 13 (NFC/RFID). See [Errors](errors.md).

#### Read Block

Reads one 32-bit block from a T5577/T5557 card.

```
b 3
b 3 51243648
```

The reader must be running (`r 1`) and the card on the antenna. The block is 0 to 7; block 0 can be read even though it cannot be written. The optional second argument is the card's password in hex, needed only for a card in password mode.

##### What it prints

```
=== RFID Block 3 ===
Value:        12345678
```

followed by a few lines on how reliable the read was:

- `Repeats` - how many times the card repeated the same value. Two or more means the read is reliable; `1 (single alignment - not confirmed)` is one clean read and not a confirmation.
- `Alignment` - `UNVERIFIED` or `CARRIED, NOT CONFIRMED` means the value may be shifted by a few bits. Run `b 0` first or read again.
- `Attempts` - how many tries it took. The command retries until the read is confirmed.

If there is no card, or the signal is too weak, the command refuses with a message such as `idle noise, not a read` instead of printing a value.

##### Password

A read with a password looks like a write to a card that is not in password mode, and could reprogram it. So the command first reads block 0 and refuses the password unless the card is in password mode. Nothing is sent in that case; run the command without the password.

This command replaced Raw Bits at the same id, so callers of the old `raw_bits()` binding must move to `read_block()`.


Wire command: `w\p\b`

| Arg | Wire type |
|---|---|
| block | dec |
| password | string |

Returns: block (dec), value (hex), rate (decU32), line_code (dec), repeats (dec), cells (decU32), attempts (dec)

```python
dev.wireless.rfid.read_block(block: int, password: str) -> Result
```
```c
ow_status ow_wireless_rfid_read_block(ow_device* dev, int32_t block, const char* password, int32_t* block_out, uint32_t* value, int32_t* rate, int32_t* line_code, int32_t* repeats, int32_t* cells, int32_t* attempts);
```
```rust
dev.wireless().rfid().read_block(block: i32, password: &str) -> Result<(i32, u32, i32, i32, i32, i32, i32), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.read_block(block, password)   # returns value; check dev.ok
```

## fsk_read

FSK read. Read an FSK tag (HID Prox, AWID, ioProx, Paradox, Pyramid, Destron) - the FSK stage of Read All, standalone

Requires power zone 13 (NFC/RFID). See [Errors](errors.md).

#### FSK Read

Reads an FSK card such as HID Prox, AWID, ioProx, Paradox, Pyramid or Destron.

```
f
f 400
```

The reader must be running (`r 1`). The command only listens; nothing is sent to the card. The optional argument is the read window in milliseconds (default 300, longest 5000).

##### What it prints

`Reading the card on the antenna...` opens, then one result line:

- `Found:  HID Prox  FC 12  CN 3456  id 2004A1B2C3` - the format, the facility code and card number when the format has them, and the card id.
- `Saw a card but could not confirm it - hold it still and run f again.` - something was read once but a second read did not agree. Two reads must agree before a card is reported, so hold the card still on the antenna.
- `No FSK card found - hold an FSK card on the antenna, or use l to read any type.` - nothing was read.
- `No carrier at the antenna - check the RFID board.` - the field is not reaching the antenna: check that the RFID board is seated.
- `FSK read: no reply from the DISPLAY` - the display did not answer; run `r 0`, then `r 1`.

Use `p` for Indala, `l` to read any type, and `b` to read a block from a T5577 card.


Wire command: `w\p\f`

| Arg | Wire type |
|---|---|
| window_ms | dec |

Returns: format (dec), modulation (dec), id (hexbytes)

```python
dev.wireless.rfid.fsk_read(window_ms: int) -> Result
```
```c
ow_status ow_wireless_rfid_fsk_read(ow_device* dev, int32_t window_ms, int32_t* format, int32_t* modulation, uint8_t* id, size_t id_cap, size_t* id_len);
```
```rust
dev.wireless().rfid().fsk_read(window_ms: i32) -> Result<(i32, i32, Vec<u8>), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.fsk_read(window_ms)   # returns value; check dev.ok
```

## verify_block

Verify Block. Read one block back and compare it with an expected value

Requires power zone 13 (NFC/RFID). See [Errors](errors.md).

#### Verify Block

Reads one block and compares it with the value you expected.

```
x 3 12345678
v 3 12345678
v 3 12345678 51243648
```

This is what confirms an `x` write: `x` sends the block and never checks it. The reader must be running (`r 1`). The optional third argument is the card's password in hex, needed only for a card in password mode; as with `b`, it is refused unless the card is in password mode.

The command prints the value it read, the value you expected, and `Verify: MATCH` or `Verify: MISMATCH`, so a mismatch shows what the card actually holds.

For scripts, the success flag only says a trustworthy read was delivered; read `match` for the outcome.


Wire command: `w\p\v`

| Arg | Wire type |
|---|---|
| block | dec |
| expected | hex |
| password | string |

Returns: block (dec), value (hex), match (bool), rate (decU32), repeats (dec)

```python
dev.wireless.rfid.verify_block(block: int, expected: int, password: str) -> Result
```
```c
ow_status ow_wireless_rfid_verify_block(ow_device* dev, int32_t block, uint32_t expected, const char* password, int32_t* block_out, uint32_t* value, bool* match, int32_t* rate, int32_t* repeats);
```
```rust
dev.wireless().rfid().verify_block(block: i32, expected: u32, password: &str) -> Result<(i32, u32, bool, i32, i32), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.verify_block(block, expected, password)   # returns value; check dev.ok
```

## psk_read

PSK Read. Detect the PSK sub-carrier, demodulate it and identify the card

Requires power zone 13 (NFC/RFID). See [Errors](errors.md).

#### PSK Read

Reads an Indala card, or any card that uses PSK modulation.

```
p
p 400
```

The reader must be running (`r 1`). The command only listens; nothing is sent to the card. The optional argument is the read window in milliseconds (default 300, longest 5000). A longer window does not read a card any better.

##### What it prints

`Reading the card on the antenna...` opens, then one result line:

- `Found:  Indala  FC 203  CN 36922  id A0000000A7A0E2E1` - the format, the facility code and card number when the format has them, and the card id.
- `Saw a card but could not confirm it - hold it still and run p again.` - something was read once but a second read did not agree. Two reads must agree before a card is reported, so hold the card still on the antenna.
- `No Indala card found - hold an Indala card on the antenna, or use l to read any type.` - nothing was read. A card that is not PSK, such as an EM4100 or HID card, is not found by `p`; use `l` for any type.
- `No carrier at the antenna - check the RFID board.` - the field is not reaching the antenna: check that the RFID board is seated.


Wire command: `w\p\p`

| Arg | Wire type |
|---|---|
| window_ms | dec |

Returns: format (dec), sub_carrier (dec), rate (decU32), lock_permille (decU32), confidence (dec), facility (decU32), card_number (decU32), id (hexbytes)

```python
dev.wireless.rfid.psk_read(window_ms: int) -> Result
```
```c
ow_status ow_wireless_rfid_psk_read(ow_device* dev, int32_t window_ms, int32_t* format, int32_t* sub_carrier, int32_t* rate, int32_t* lock_permille, int32_t* confidence, int32_t* facility, int32_t* card_number, uint8_t* id, size_t id_cap, size_t* id_len);
```
```rust
dev.wireless().rfid().psk_read(window_ms: i32) -> Result<(i32, i32, i32, i32, i32, i32, i32, Vec<u8>), OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.psk_read(window_ms)   # returns value; check dev.ok
```

## read_all

Read All. Sweep ASK, then PSK, then FSK, and report the first format that decodes twice

Requires power zone 13 (NFC/RFID). See [Errors](errors.md).

#### Read All

Reads whatever 125 kHz card is on the antenna without being told what it is.

```
l
l 400
l 300 1
l on
l off
```

The first argument is a read window in milliseconds (default 300, longest 5000), or `on` to start a continuous search, or `off` to stop it. With `on`, each card is reported as it is read and as an `rfid` event; stop with `l off`. The second argument, `1`, restarts the reader field before reading.

The reader must be running (`r 1`). The command only listens; nothing is sent to the card.

##### What it prints

`Reading the card on the antenna...` opens, then one line per card type tried - `  EM4100: found` or `  EM4100: not found`, then `Indala`, then `HID`. The search stops at the first type that is read, so only the types up to the hit appear. The last line is the result:

- `Found:  Indala  FC 203  CN 36922  id A0000000A7A0E2E1` - the format, the facility code and card number when the format has them, and the card id.
- `Saw a card but could not confirm it - hold it still and run l again.` - something was read once but a second read did not agree.
- `No card found - hold a 125 kHz card on the antenna and run l again.` - nothing was read.
- `No carrier at the antenna - check the RFID board.` - the field is not reaching the antenna: check that the RFID board is seated.

##### Confirmation

A card is reported only when two separate reads of the field agree. This keeps a noisy read from being reported as a card number that is not there. Hold the card still while `l` runs.

A card that `l` reads and confirms is kept, so `y save` and `w clone` can use it. A card that was not confirmed is not kept.

##### After block commands

`b`, `v`, `w` and `x` leave a T5577 card repeating a block, which hides its normal data. `l` restarts the reader field first when one of them has run. Pass `1` as the second argument to restart the field every time.


Wire command: `w\p\l`

| Arg | Wire type |
|---|---|
| verb | string |
| cycle | dec |

Returns: result (string)

```python
dev.wireless.rfid.read_all(verb: str, cycle: int) -> Result
```
```c
ow_status ow_wireless_rfid_read_all(ow_device* dev, const char* verb, int32_t cycle, char* result, size_t result_cap);
```
```rust
dev.wireless().rfid().read_all(verb: &str, cycle: i32) -> Result<String, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.read_all(verb, cycle)   # returns value; check dev.ok
```

## emulate

Emulate Tag. Emulate a credential to an external 125 kHz reader

Requires power zone 13 (NFC/RFID). See [Errors](errors.md).

#### Emulate Tag

Turns the board into a 125 kHz tag for an external reader. The DISPLAY's PIO player is clocked by the reader's own field and modulates it one carrier cycle at a time, so the reader sees a card.

```
u                                              status
u off                                          stop
u on last [damp|inject|both] [inv] [pulse N]    emulate the DISPLAY's last decode
u on <name> [damp|inject|both] [inv] [pulse N]  emulate /rfid/saved/<name>.rfid
```

The options come after the subject, in any order. Defaults: `damp`, not inverted, `pulse 15`.

- `damp` - Q1 loads the tank, which is how a passive tag modulates.
- `inject` - the bridge pushes current into the coil in phase at each zero crossing.
- `both` - damp and inject together.
- `inv` flips the amplitude polarity of the frame.
- `pulse N` - inject pulse width in loops of 16 system cycles, 1 to 31 (default 15, about 1 us).

If the reader is off, `u on` starts it. A second `u on` while emulating stops the running session first, so one command re-targets. `on last` emulates the DISPLAY's last decode - EM4100, HID and Indala, read from the console or the panel; if nothing has been read it answers "no card has been read yet", so read a card first or use `u on <name>`. It is not a copy held here; a saved record crosses its format, id, facility code and card number, and whether that format can be emulated is the DISPLAY's answer, printed as the refusal reason. Not every format can be built today: FDX-B (a biphase-a block 0), Indala 224 and EM4100 at RF/32 come back as the generic stream-build refusal.

Status is one line: `Emulation ON|OFF`, the format, the mode, `inv`, `frame` (carrier cycles in one frame), `modulated` (carrier cycles modulated) and `passes` (whole frames played) - both best effort, because the DISPLAY samples them from its service loop - `field` (fieldScore: plausible 100-150 kHz carrier periods seen in the last service pass; 0 means no reader field, higher means a reader is clocking the player; a liveness indicator, not a rate) and `clocked` (whether the service loop saw the player advance - best effort as well; a low count or `no` is service cadence, not a transmit failure).

While emulating, the DISPLAY answers busy to: the reader start (`r 1`), the badge search (console and panel), block reads and writes, the carrier-gate and pull-level tune constants, read-all (`l`) and the FSK and PSK window reads. The player owns the carrier pin, the pull pin and the PWM slice they share, and every decode would read the board's own frame. `u off`, `r 0` or a stats clear ends the session.


Wire command: `w\p\u`

| Arg | Wire type |
|---|---|
| verb | string |
| name | string |

Returns: result (string)

```python
dev.wireless.rfid.emulate(verb: str, name: str) -> Result
```
```c
ow_status ow_wireless_rfid_emulate(ow_device* dev, const char* verb, const char* name, char* result, size_t result_cap);
```
```rust
dev.wireless().rfid().emulate(verb: &str, name: &str) -> Result<String, OwError>
```

The C and Rust signatures above are also the WASM guest signatures - the device API surface is identical; only the transport differs (`ow_open_wasm(&dev)` in C, `OneWili::open()` in Rust).
```rthon
dev.wireless.rfid.emulate(verb, name)   # returns value; check dev.ok
```

## Events

Spontaneous frames this menu emits (not command responses). Text events arrive as `[*<id> ...]` frames (Python: `Transport.events`; C: `ow_poll_text_event`; Rust: `poll_event` -> `Event::Text`); binary events use the binary API below. The on-device rthon and WASM bindings do not receive event streams; menus that expose a polled receive command (for example `receive_canfd`) are the on-device path.

### `rfid` (text)

125 kHz tag stream: format, facility code and card number when the format has them, and id of each tag decoded while 's 1' is on or a search started by 'l on' is running

| Payload field | Wire type |
|---|---|
| data | string |

### `rfid_wave` (text)

Wave scope output of 'e': one line per event - dump samples, wave-scope state, saved filename

| Payload field | Wire type |
|---|---|
| data | string |
