"""FPGA menu - generated from fwMenuFPGA. Do not edit."""
from __future__ import annotations

from result import Result

from .. import encoding
from ..menubase import MenuBase
from ..transport import Transport


class FPGA(MenuBase):
    r"""FPGA (``h\f``)."""

    def load_design(self, path: str) -> Result:
        r"""Load Design.

        Wire: ``h\f\l``

        Load a custom FPGA design from a .fwfpga container: directions are set from the container header before programming, the design's ID block must match it, then the outputs are armed

        Loads a .fwfpga container (bitstream + IO-direction metadata) into the iCE40. A bare .bin is refused. Sequence: disarm the running design, RP2350 header pins to input, level-shifter directions from the container's IO profile, CRESET, stream the bitstream (CRC checked), wait for CDONE, read the fabric ID block at 0x70 and require it to match the header, write IO_ARM (0x0F) = 1, then set the RP2350 side per profile. Any failure restores the stock gateware and the reply is a failure with the failed check named. Requires power zone 6. See Also: t (Restore Stock), s (Status).

        Enter the .fwfpga container path (e.g. /fpga/hello_blink.fwfpga)

        Args:
            path: path (string).

        Returns:
            Result: Ok(id: int, version: int, cdone: bool, loadms: int) or Err(message).
        """
        return self._call("l", [encoding.enc_str(path)], ["int", "int", "bool", "int"])

    def restore_stock(self) -> Result:
        r"""Restore Stock.

        Wire: ``h\f\t``

        Disarm any custom design and reload the gateware bundled in this firmware, then re-apply the stock IO-direction settings

        Returns the FPGA to the image embedded in the firmware (the same one loaded at boot) and re-applies the IO-direction and I2C pull-up settings from the Settings menus. Safe to call at any time; also what every load failure falls back to. Requires power zone 6.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("t", [], [])

    def status(self) -> Result:
        r"""Status.

        Wire: ``h\f\s``

        Report which gateware is loaded (stock|file|nvcm|none), whether a custom design is armed, live CDONE, design id/version/capabilities, FPGA clock, the packed IO profile, design name, last load time and the last error token

        Space-separated fields, appended-to only: source armed cdone id version caps clockhz profile name loadms error. 'profile' is the 10-signal x 3-bit packed IO profile (signal order spi_miso spi_cs spi_sclk spi_mosi uart_tx uart_rx uart_cts uart_rts gpio26 gpio27; modes 0 PASS_OUT 1 PASS_IN 2 FPGA_OUT 3 FPGA_IN 4 LINK_RP2F 5 LINK_F2RP 6 OFF). 'error' is '-' when the last operation succeeded. 'contention' is '-' when the self-checks are clean, else the first finding: rp:<signal> (an RP2350 output reads the other level), fabric:<signal> (shell register 0x0D/0x0E: an FPGA_OUT pad is fought at the header), prearm:<signal> (an inner net was driven before IO_ARM; the load was refused).

        Returns:
            Result: Ok(source: str, armed: bool, cdone: bool, id: int, version: int, caps: int, clockhz: int, profile: int, name: str, loadms: int, error: str, contention: str) or Err(message).
        """
        return self._call("s", [], ["str", "bool", "bool", "int", "int", "hex", "int", "hex", "str", "int", "str", "str"])

    def read_register(self, addr: int, count: int) -> Result:
        r"""Read Register.

        Wire: ``h\f\r``

        Read count bytes from the FPGA register bus starting at addr, inside an IO_CONFIG_EN window

        Reads the fw_spi_slave register bus (SPI1 to the FPGA while IO_CONFIG_EN is high). Addresses auto-increment per byte except the stream FIFO window (0x60-0x61) which holds. The ID block is 16 bytes at 0x70. Count 1-64. Requires power zone 6.

        Enter the 7-bit register address (hex) and byte count

        Args:
            addr: addr (hex8).
            count: count (decS32).

        Returns:
            Result: Ok(data: bytes | bytearray) or Err(message).
        """
        return self._call("r", [encoding.enc_hex(addr, 2), encoding.enc_int(count)], ["bytes"])

    def write_register(self, addr: int, data: bytes | bytearray) -> Result:
        r"""Write Register.

        Wire: ``h\f\w``

        Write bytes to the FPGA register bus starting at addr, inside an IO_CONFIG_EN window

        Writes the fw_spi_slave register bus. User designs own 0x10-0x5F; 0x0F is IO_ARM (do not clear it by hand while a design is driving pins unless you mean to tri-state them). Up to 64 bytes. Requires power zone 6.

        Enter the 7-bit register address (hex) then the data bytes (hex)

        Args:
            addr: addr (hex8).
            data: data (hexbytes).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("w", [encoding.enc_hex(addr, 2), encoding.enc_bytes(data)], [])

    def stream_read(self, count: int) -> Result:
        r"""Stream Read.

        Wire: ``h\f\x``

        Burst-read count bytes from the fw2_shell stream FIFO (register 0x61, hold-address) and return them as hex

        Pulls up to 256 bytes per call from the armed design's FPGA->RP2350 FIFO. Fails if no design with the STREAM capability is armed. Requires power zone 6.

        Enter the number of bytes to pull from the design's RX FIFO

        Args:
            count: count (decS32).

        Returns:
            Result: Ok(data: bytes | bytearray) or Err(message).
        """
        return self._call("x", [encoding.enc_int(count)], ["bytes"])

    def capture_to_file(self, count: int, path: str) -> Result:
        r"""Capture Stream To File.

        Wire: ``h\f\c``

        Pull count bytes from the armed design's stream FIFO in 256-byte hold-address bursts and write them to a file on the SD card; fetch it with the file-system send-to-PC command

        Binary transport for the stream FIFO: the console hex path (x) tops out around a few KB/s, so larger captures go to a file. Count 1..1048576. The design must be armed with the STREAM capability. Reply is the bytes written and the elapsed milliseconds (fabric + SD write). Requires power zone 6.

        Enter the byte count then the destination file path

        Args:
            count: count (decS32).
            path: path (string).

        Returns:
            Result: Ok(bytes: int, ms: int) or Err(message).
        """
        return self._call("c", [encoding.enc_int(count), encoding.enc_str(path)], ["int", "int"])

    def pio_link_capture(self, count: int, path: str) -> Result:
        r"""PIO Link Capture.

        Wire: ``h\f\p``

        T2 parallel link: PIO1 samples GPIO8-15 on every rising edge of GPIO26 (the armed design drives both over the inner nets), DMA into PSRAM, then write the bytes to a file on the SD card

        Requires an armed design with the PIO_LINK capability (profile LINK_F2RP on the eight shifter signals and GPIO26). Count 1..262144 (PSRAM staging). Refused while the logic analyzer or serial LEDs hold PIO1. Reply: bytes captured and the capture time in ms (DMA only, SD write excluded). Requires power zone 6.

        Enter the byte count then the destination file path

        Args:
            count: count (decS32).
            path: path (string).

        Returns:
            Result: Ok(bytes: int, ms: int) or Err(message).
        """
        return self._call("p", [encoding.enc_int(count), encoding.enc_str(path)], ["int", "int"])

    def link_stream(self, count: int, path: str, div: int) -> Result:
        r"""Link Stream.

        Wire: ``h\f\k``

        RP2350-clocked PIO link with lossless back-pressure: capture a continuous FPGA->RP2350 stream to a file, or send a counter pattern RP2350->FPGA, depending on the armed design's profile

        The RP2350 PIO drives the link clock on GPIO26 and stops it whenever its buffers are full (capture) or empty (send), so no byte is ever lost. Capture: data pins LINK_F2RP, bytes go to the file in one unbroken stream (two 16 KB SRAM halves, the SD write of one overlaps the fill of the other). Send: data pins LINK_RP2F, a repeating 00..FF counter is clocked out and the design checks it. Needs an armed design with the PIO_LINK capability and GPIO26 LINK_RP2F; refused while the logic analyzer or serial LEDs hold PIO1. Reply: bytes and total milliseconds. Requires power zone 6.

        Enter the byte count, the file path (- when sending), and the PIO clock divider (1-255, 2 = default)

        Args:
            count: count (decS32).
            path: path (string).
            div: div (decS32).

        Returns:
            Result: Ok(bytes: int, ms: int) or Err(message).
        """
        return self._call("k", [encoding.enc_int(count), encoding.enc_str(path), encoding.enc_int(div)], ["int", "int"])
