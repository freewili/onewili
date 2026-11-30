"""IO Directions menu - generated from fwMenuIODirectionSettings. Do not edit."""
from __future__ import annotations

from result import Result

from ..menubase import MenuBase
from ..transport import Transport


class IODirectionSettings(MenuBase):
    r"""IO Directions (``h\s\o``)."""

    def s_pi1_rx12(self) -> Result:
        r"""SPI1 Rx (12).

        Wire: ``h\s\o\a``

        IO direction for SPI1 Rx pin 12 (out/in)

        Each call toggles the setting. ``set_s_pi1_rx12(on)`` sets it and ``get_s_pi1_rx12()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("a", [], [])

    def set_s_pi1_rx12(self, on: bool) -> Result:
        r"""SPI1 Rx (12): switch it on (True) or off (False).

        Wire: ``h\s\o\a 1`` / ``h\s\o\a 0``, then ``h\s\o\a?`` to confirm the value took (saved on the board like a toggle).

        IO direction for SPI1 Rx pin 12 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("a", on)

    def get_s_pi1_rx12(self) -> Result:
        r"""SPI1 Rx (12): read whether it is on (no side effect).

        Wire: ``h\s\o\a?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("a", ["bool"])

    def g_pio2626(self) -> Result:
        r"""GPIO 26 (26).

        Wire: ``h\s\o\b``

        IO direction for GPIO 26 (out/in)

        Each call toggles the setting. ``set_g_pio2626(on)`` sets it and ``get_g_pio2626()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("b", [], [])

    def set_g_pio2626(self, on: bool) -> Result:
        r"""GPIO 26 (26): switch it on (True) or off (False).

        Wire: ``h\s\o\b 1`` / ``h\s\o\b 0``, then ``h\s\o\b?`` to confirm the value took (saved on the board like a toggle).

        IO direction for GPIO 26 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("b", on)

    def get_g_pio2626(self) -> Result:
        r"""GPIO 26 (26): read whether it is on (no side effect).

        Wire: ``h\s\o\b?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("b", ["bool"])

    def s_pi1cs13(self) -> Result:
        r"""SPI1 CS (13).

        Wire: ``h\s\o\c``

        IO direction for SPI1 CS pin 13 (out/in)

        Each call toggles the setting. ``set_s_pi1cs13(on)`` sets it and ``get_s_pi1cs13()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("c", [], [])

    def set_s_pi1cs13(self, on: bool) -> Result:
        r"""SPI1 CS (13): switch it on (True) or off (False).

        Wire: ``h\s\o\c 1`` / ``h\s\o\c 0``, then ``h\s\o\c?`` to confirm the value took (saved on the board like a toggle).

        IO direction for SPI1 CS pin 13 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("c", on)

    def get_s_pi1cs13(self) -> Result:
        r"""SPI1 CS (13): read whether it is on (no side effect).

        Wire: ``h\s\o\c?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("c", ["bool"])

    def g_pio27(self) -> Result:
        r"""GPIO (27).

        Wire: ``h\s\o\l``

        IO direction for GPIO 27 (out/in)

        Each call toggles the setting. ``set_g_pio27(on)`` sets it and ``get_g_pio27()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("l", [], [])

    def set_g_pio27(self, on: bool) -> Result:
        r"""GPIO (27): switch it on (True) or off (False).

        Wire: ``h\s\o\l 1`` / ``h\s\o\l 0``, then ``h\s\o\l?`` to confirm the value took (saved on the board like a toggle).

        IO direction for GPIO 27 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("l", on)

    def get_g_pio27(self) -> Result:
        r"""GPIO (27): read whether it is on (no side effect).

        Wire: ``h\s\o\l?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("l", ["bool"])

    def u_art1_rx9(self) -> Result:
        r"""UART1 Rx (9).

        Wire: ``h\s\o\e``

        IO direction for UART1 Rx pin 9 (out/in)

        Each call toggles the setting. ``set_u_art1_rx9(on)`` sets it and ``get_u_art1_rx9()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("e", [], [])

    def set_u_art1_rx9(self, on: bool) -> Result:
        r"""UART1 Rx (9): switch it on (True) or off (False).

        Wire: ``h\s\o\e 1`` / ``h\s\o\e 0``, then ``h\s\o\e?`` to confirm the value took (saved on the board like a toggle).

        IO direction for UART1 Rx pin 9 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("e", on)

    def get_u_art1_rx9(self) -> Result:
        r"""UART1 Rx (9): read whether it is on (no side effect).

        Wire: ``h\s\o\e?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("e", ["bool"])

    def u_art1cts10(self) -> Result:
        r"""UART1 CTS (10).

        Wire: ``h\s\o\f``

        IO direction for UART1 CTS pin 10 (out/in)

        Each call toggles the setting. ``set_u_art1cts10(on)`` sets it and ``get_u_art1cts10()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("f", [], [])

    def set_u_art1cts10(self, on: bool) -> Result:
        r"""UART1 CTS (10): switch it on (True) or off (False).

        Wire: ``h\s\o\f 1`` / ``h\s\o\f 0``, then ``h\s\o\f?`` to confirm the value took (saved on the board like a toggle).

        IO direction for UART1 CTS pin 10 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("f", on)

    def get_u_art1cts10(self) -> Result:
        r"""UART1 CTS (10): read whether it is on (no side effect).

        Wire: ``h\s\o\f?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("f", ["bool"])

    def u_art1_tx8(self) -> Result:
        r"""UART1 Tx (8).

        Wire: ``h\s\o\g``

        IO direction for UART1 Tx pin 8 (out/in)

        Each call toggles the setting. ``set_u_art1_tx8(on)`` sets it and ``get_u_art1_tx8()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("g", [], [])

    def set_u_art1_tx8(self, on: bool) -> Result:
        r"""UART1 Tx (8): switch it on (True) or off (False).

        Wire: ``h\s\o\g 1`` / ``h\s\o\g 0``, then ``h\s\o\g?`` to confirm the value took (saved on the board like a toggle).

        IO direction for UART1 Tx pin 8 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("g", on)

    def get_u_art1_tx8(self) -> Result:
        r"""UART1 Tx (8): read whether it is on (no side effect).

        Wire: ``h\s\o\g?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("g", ["bool"])

    def u_art1rts11(self) -> Result:
        r"""UART1 RTS (11).

        Wire: ``h\s\o\m``

        IO direction for UART1 RTS pin 11 (out/in)

        Each call toggles the setting. ``set_u_art1rts11(on)`` sets it and ``get_u_art1rts11()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("m", [], [])

    def set_u_art1rts11(self, on: bool) -> Result:
        r"""UART1 RTS (11): switch it on (True) or off (False).

        Wire: ``h\s\o\m 1`` / ``h\s\o\m 0``, then ``h\s\o\m?`` to confirm the value took (saved on the board like a toggle).

        IO direction for UART1 RTS pin 11 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("m", on)

    def get_u_art1rts11(self) -> Result:
        r"""UART1 RTS (11): read whether it is on (no side effect).

        Wire: ``h\s\o\m?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("m", ["bool"])

    def s_pi1_tx15(self) -> Result:
        r"""SPI1 Tx (15).

        Wire: ``h\s\o\i``

        IO direction for SPI1 Tx pin 15 (out/in)

        Each call toggles the setting. ``set_s_pi1_tx15(on)`` sets it and ``get_s_pi1_tx15()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("i", [], [])

    def set_s_pi1_tx15(self, on: bool) -> Result:
        r"""SPI1 Tx (15): switch it on (True) or off (False).

        Wire: ``h\s\o\i 1`` / ``h\s\o\i 0``, then ``h\s\o\i?`` to confirm the value took (saved on the board like a toggle).

        IO direction for SPI1 Tx pin 15 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("i", on)

    def get_s_pi1_tx15(self) -> Result:
        r"""SPI1 Tx (15): read whether it is on (no side effect).

        Wire: ``h\s\o\i?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("i", ["bool"])

    def s_pi1sclk14(self) -> Result:
        r"""SPI1 SCLK (14).

        Wire: ``h\s\o\j``

        IO direction for SPI1 SCLK pin 14 (out/in)

        Each call toggles the setting. ``set_s_pi1sclk14(on)`` sets it and ``get_s_pi1sclk14()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("j", [], [])

    def set_s_pi1sclk14(self, on: bool) -> Result:
        r"""SPI1 SCLK (14): switch it on (True) or off (False).

        Wire: ``h\s\o\j 1`` / ``h\s\o\j 0``, then ``h\s\o\j?`` to confirm the value took (saved on the board like a toggle).

        IO direction for SPI1 SCLK pin 14 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("j", on)

    def get_s_pi1sclk14(self) -> Result:
        r"""SPI1 SCLK (14): read whether it is on (no side effect).

        Wire: ``h\s\o\j?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("j", ["bool"])

    def g_pio2525(self) -> Result:
        r"""GPIO25 (25).

        Wire: ``h\s\o\k``

        IO direction for GPIO 25 (out/in)

        Each call toggles the setting. ``set_g_pio2525(on)`` sets it and ``get_g_pio2525()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("k", [], [])

    def set_g_pio2525(self, on: bool) -> Result:
        r"""GPIO25 (25): switch it on (True) or off (False).

        Wire: ``h\s\o\k 1`` / ``h\s\o\k 0``, then ``h\s\o\k?`` to confirm the value took (saved on the board like a toggle).

        IO direction for GPIO 25 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("k", on)

    def get_g_pio2525(self) -> Result:
        r"""GPIO25 (25): read whether it is on (no side effect).

        Wire: ``h\s\o\k?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("k", ["bool"])
