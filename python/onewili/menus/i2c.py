"""I2C Functions menu - generated from fwMenuI2C. Do not edit."""
from __future__ import annotations

from result import Result

from .. import encoding
from ..menubase import MenuBase
from ..transport import Transport
from .i2c_settings import I2CSettings


class I2C(MenuBase):
    r"""I2C Functions (``i\i``)."""

    #: Spontaneous event frames this menu emits (match Transport.events
    #: frames by id). payload lists (name, wire_type) pairs.
    EVENTS = {
        "i2cmon": {"binary": False, "payload": [("data_bytes", "hexbytes")], "description": "I2C monitor captured bytes"},
        "i2cslv": {"binary": False, "payload": [("data_bytes", "hexbytes")], "description": "I2C slave received master write (register, data bytes)"},
    }

    def __init__(self, transport: Transport, nav_path: str) -> None:
        super().__init__(transport, nav_path)
        self.settings = I2CSettings(transport, nav_path + "\\s")

    def i2c_write(self, address: int, register: int, data_bytes: bytes | bytearray) -> Result:
        r"""Write.

        Wire: ``i\i\w``

        Writes data bytes to a register of an I2C device

        ## Write

Writes bytes to a register of an I2C device on the breakout bus (SDA 16 / SCL 17).

### Usage
```
w 50 00 DE AD
```
Writes DE AD to register 0x00 of the device at address 0x50.

### Arguments
- `address` - 7-bit device address, two hex digits.
- `register` - register index, two hex digits.
- `dataBytes` - zero or more data bytes, two hex digits each.

### Behavior
- Every value is a two-digit hex group without a 0x prefix; anything else answers Invalid.
- Answers Failed when no device acknowledges.
- Needs the FPGA power zone.

        Hex: Address, Register, Data Byte(s) Separated By Spaces

        Args:
            address: address (hex8).
            register: register (hex8).
            data_bytes: data_bytes (hexbytes).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("w", [encoding.enc_hex(address, 2), encoding.enc_hex(register, 2), encoding.enc_bytes(data_bytes)], [])

    def i2c_read(self, address: int, register: int, length: int) -> Result:
        r"""Read.

        Wire: ``i\i\r``

        Reads data bytes from a register of an I2C device

        ## Read

Reads bytes from a register of an I2C device on the breakout bus (SDA 16 / SCL 17).

### Usage
```
r 50 00 4
```
Reads 4 bytes starting at register 0x00 of the device at address 0x50.

### Arguments
- `address` - 7-bit device address in hex.
- `register` - register index in hex.
- `length` - number of bytes to read, decimal, 1 to 256.

### Behavior
- Returns the bytes read as hex. An empty reply with a failed status means no device acknowledged.
- A length outside 1 to 256 answers Invalid.
- Needs the FPGA power zone.

        Hex: Address, Hex Register, Dec Data Length to read Separated By Spaces

        Args:
            address: address (hex8).
            register: register (hex8).
            length: length (decS32).

        Returns:
            Result: Ok(i2c_response: bytes | bytearray) or Err(message).
        """
        return self._call("r", [encoding.enc_hex(address, 2), encoding.enc_hex(register, 2), encoding.enc_int(length)], ["bytes"])

    def i2c_poll(self) -> Result:
        r"""Poll.

        Wire: ``i\i\p``

        Tests all addresses for I2C Response

        ## Poll

Probes every 7-bit address on the breakout bus (SDA 16 / SCL 17) and lists the ones that acknowledge.

### Usage
```
p
```

### Returns
- `count` - how many addresses acknowledged.
- `addresses` - those addresses in hex, lowest first; absent when count is 0.

### Behavior
- Needs the FPGA power zone.

        Returns:
            Result: Ok(count: int, addresses: bytes | bytearray) or Err(message).
        """
        return self._call("p", [], ["int", "bytes"])

    def i2c_slave_enable(self, address: int) -> Result:
        r"""I2C Slave Enable.

        Wire: ``i\i\e``

        Enables I2C slave mode at the given 7-bit address; 0 disables

        ## I2C Slave Enable

Turns this device into an I2C slave on the breakout bus (SDA 16 / SCL 17) at the given 7-bit address, backed by a 256-byte register file with auto-incrementing pointer semantics.

### Usage
```
e 17
e 0
```
`e 17` enables slave mode at address 0x17; `e 0` disables it and returns the bus to master mode using the current I2C settings.

### Behavior
- While slave mode is active the master items (Write, Read, Poll) report Failed.
- Master writes received by the slave are streamed as `i2cslv` events (`register` followed by the data bytes).
- Seed the register file with **Set I2C Slave Data** (`l`).

### Arguments
- `address` — 7-bit slave address in hex; `0` disables slave mode.

        Hex: Address (0 disables)

        Args:
            address: address (hex8).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("e", [encoding.enc_hex(address, 2)], [])

    def i2c_slave_set_data(self, data_bytes: bytes | bytearray) -> Result:
        r"""Set I2C Slave Data.

        Wire: ``i\i\l``

        Writes bytes into the I2C slave register file

        ## Set I2C Slave Data

Seeds the I2C slave register file: the first byte is the starting register index, the rest are data bytes stored from there.

### Usage
```
l 00 DE AD BE EF
```
Stores DE AD BE EF at registers 0x00-0x03.

### Behavior
- Works whether or not slave mode is currently enabled; the register file persists across enable/disable.
- Bounds-checked against the 256-byte register file.

### Arguments
- `dataBytes` — register index followed by one or more data bytes, all hex.

        Hex: Register, Data Byte(s) Separated By Spaces

        Args:
            data_bytes: data_bytes (hexbytes).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("l", [encoding.enc_bytes(data_bytes)], [])
