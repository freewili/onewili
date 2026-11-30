"""IO Directions menu - generated from fwMenuIODirectionSettings. Do not edit."""
from __future__ import annotations

from result import Result

from ..menubase import MenuBase
from ..transport import Transport


class IODirectionSettings(MenuBase):
    r"""IO Directions (``i\g\a``)."""

    def s_pi1_rx12(self) -> Result:
        r"""SPI1 Rx (12).

        Wire: ``i\g\a\a``

        IO direction for SPI1 Rx pin 12 (out/in)

        Each call toggles the setting. ``set_s_pi1_rx12(on)`` sets it and ``get_s_pi1_rx12()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("a", [], [])

    def set_s_pi1_rx12(self, on: bool) -> Result:
        r"""SPI1 Rx (12): switch it on (True) or off (False).

        Wire: ``i\g\a\a 1`` / ``i\g\a\a 0``, then ``i\g\a\a?`` to confirm the value took (saved on the board like a toggle).

        IO direction for SPI1 Rx pin 12 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("a", on)

    def get_s_pi1_rx12(self) -> Result:
        r"""SPI1 Rx (12): read whether it is on (no side effect).

        Wire: ``i\g\a\a?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("a", ["bool"])

    def g_pio2626(self) -> Result:
        r"""GPIO 26 (26).

        Wire: ``i\g\a\b``

        IO direction for GPIO 26 (out/in)

        Each call toggles the setting. ``set_g_pio2626(on)`` sets it and ``get_g_pio2626()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("b", [], [])

    def set_g_pio2626(self, on: bool) -> Result:
        r"""GPIO 26 (26): switch it on (True) or off (False).

        Wire: ``i\g\a\b 1`` / ``i\g\a\b 0``, then ``i\g\a\b?`` to confirm the value took (saved on the board like a toggle).

        IO direction for GPIO 26 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("b", on)

    def get_g_pio2626(self) -> Result:
        r"""GPIO 26 (26): read whether it is on (no side effect).

        Wire: ``i\g\a\b?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("b", ["bool"])

    def s_pi1cs13(self) -> Result:
        r"""SPI1 CS (13).

        Wire: ``i\g\a\c``

        IO direction for SPI1 CS pin 13 (out/in)

        Each call toggles the setting. ``set_s_pi1cs13(on)`` sets it and ``get_s_pi1cs13()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("c", [], [])

    def set_s_pi1cs13(self, on: bool) -> Result:
        r"""SPI1 CS (13): switch it on (True) or off (False).

        Wire: ``i\g\a\c 1`` / ``i\g\a\c 0``, then ``i\g\a\c?`` to confirm the value took (saved on the board like a toggle).

        IO direction for SPI1 CS pin 13 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("c", on)

    def get_s_pi1cs13(self) -> Result:
        r"""SPI1 CS (13): read whether it is on (no side effect).

        Wire: ``i\g\a\c?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("c", ["bool"])

    def g_pio27(self) -> Result:
        r"""GPIO (27).

        Wire: ``i\g\a\l``

        IO direction for GPIO 27 (out/in)

        Each call toggles the setting. ``set_g_pio27(on)`` sets it and ``get_g_pio27()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("l", [], [])

    def set_g_pio27(self, on: bool) -> Result:
        r"""GPIO (27): switch it on (True) or off (False).

        Wire: ``i\g\a\l 1`` / ``i\g\a\l 0``, then ``i\g\a\l?`` to confirm the value took (saved on the board like a toggle).

        IO direction for GPIO 27 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("l", on)

    def get_g_pio27(self) -> Result:
        r"""GPIO (27): read whether it is on (no side effect).

        Wire: ``i\g\a\l?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("l", ["bool"])

    def u_art1_rx9(self) -> Result:
        r"""UART1 Rx (9).

        Wire: ``i\g\a\e``

        IO direction for UART1 Rx pin 9 (out/in)

        Each call toggles the setting. ``set_u_art1_rx9(on)`` sets it and ``get_u_art1_rx9()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("e", [], [])

    def set_u_art1_rx9(self, on: bool) -> Result:
        r"""UART1 Rx (9): switch it on (True) or off (False).

        Wire: ``i\g\a\e 1`` / ``i\g\a\e 0``, then ``i\g\a\e?`` to confirm the value took (saved on the board like a toggle).

        IO direction for UART1 Rx pin 9 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("e", on)

    def get_u_art1_rx9(self) -> Result:
        r"""UART1 Rx (9): read whether it is on (no side effect).

        Wire: ``i\g\a\e?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("e", ["bool"])

    def u_art1cts10(self) -> Result:
        r"""UART1 CTS (10).

        Wire: ``i\g\a\f``

        IO direction for UART1 CTS pin 10 (out/in)

        Each call toggles the setting. ``set_u_art1cts10(on)`` sets it and ``get_u_art1cts10()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("f", [], [])

    def set_u_art1cts10(self, on: bool) -> Result:
        r"""UART1 CTS (10): switch it on (True) or off (False).

        Wire: ``i\g\a\f 1`` / ``i\g\a\f 0``, then ``i\g\a\f?`` to confirm the value took (saved on the board like a toggle).

        IO direction for UART1 CTS pin 10 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("f", on)

    def get_u_art1cts10(self) -> Result:
        r"""UART1 CTS (10): read whether it is on (no side effect).

        Wire: ``i\g\a\f?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("f", ["bool"])

    def u_art1_tx8(self) -> Result:
        r"""UART1 Tx (8).

        Wire: ``i\g\a\g``

        IO direction for UART1 Tx pin 8 (out/in)

        Each call toggles the setting. ``set_u_art1_tx8(on)`` sets it and ``get_u_art1_tx8()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("g", [], [])

    def set_u_art1_tx8(self, on: bool) -> Result:
        r"""UART1 Tx (8): switch it on (True) or off (False).

        Wire: ``i\g\a\g 1`` / ``i\g\a\g 0``, then ``i\g\a\g?`` to confirm the value took (saved on the board like a toggle).

        IO direction for UART1 Tx pin 8 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("g", on)

    def get_u_art1_tx8(self) -> Result:
        r"""UART1 Tx (8): read whether it is on (no side effect).

        Wire: ``i\g\a\g?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("g", ["bool"])

    def u_art1rts11(self) -> Result:
        r"""UART1 RTS (11).

        Wire: ``i\g\a\m``

        IO direction for UART1 RTS pin 11 (out/in)

        Each call toggles the setting. ``set_u_art1rts11(on)`` sets it and ``get_u_art1rts11()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("m", [], [])

    def set_u_art1rts11(self, on: bool) -> Result:
        r"""UART1 RTS (11): switch it on (True) or off (False).

        Wire: ``i\g\a\m 1`` / ``i\g\a\m 0``, then ``i\g\a\m?`` to confirm the value took (saved on the board like a toggle).

        IO direction for UART1 RTS pin 11 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("m", on)

    def get_u_art1rts11(self) -> Result:
        r"""UART1 RTS (11): read whether it is on (no side effect).

        Wire: ``i\g\a\m?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("m", ["bool"])

    def s_pi1_tx15(self) -> Result:
        r"""SPI1 Tx (15).

        Wire: ``i\g\a\i``

        IO direction for SPI1 Tx pin 15 (out/in)

        Each call toggles the setting. ``set_s_pi1_tx15(on)`` sets it and ``get_s_pi1_tx15()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("i", [], [])

    def set_s_pi1_tx15(self, on: bool) -> Result:
        r"""SPI1 Tx (15): switch it on (True) or off (False).

        Wire: ``i\g\a\i 1`` / ``i\g\a\i 0``, then ``i\g\a\i?`` to confirm the value took (saved on the board like a toggle).

        IO direction for SPI1 Tx pin 15 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("i", on)

    def get_s_pi1_tx15(self) -> Result:
        r"""SPI1 Tx (15): read whether it is on (no side effect).

        Wire: ``i\g\a\i?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("i", ["bool"])

    def s_pi1sclk14(self) -> Result:
        r"""SPI1 SCLK (14).

        Wire: ``i\g\a\j``

        IO direction for SPI1 SCLK pin 14 (out/in)

        Each call toggles the setting. ``set_s_pi1sclk14(on)`` sets it and ``get_s_pi1sclk14()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("j", [], [])

    def set_s_pi1sclk14(self, on: bool) -> Result:
        r"""SPI1 SCLK (14): switch it on (True) or off (False).

        Wire: ``i\g\a\j 1`` / ``i\g\a\j 0``, then ``i\g\a\j?`` to confirm the value took (saved on the board like a toggle).

        IO direction for SPI1 SCLK pin 14 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("j", on)

    def get_s_pi1sclk14(self) -> Result:
        r"""SPI1 SCLK (14): read whether it is on (no side effect).

        Wire: ``i\g\a\j?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("j", ["bool"])

    def g_pio2525(self) -> Result:
        r"""GPIO25 (25).

        Wire: ``i\g\a\k``

        IO direction for GPIO 25 (out/in)

        Each call toggles the setting. ``set_g_pio2525(on)`` sets it and ``get_g_pio2525()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("k", [], [])

    def set_g_pio2525(self, on: bool) -> Result:
        r"""GPIO25 (25): switch it on (True) or off (False).

        Wire: ``i\g\a\k 1`` / ``i\g\a\k 0``, then ``i\g\a\k?`` to confirm the value took (saved on the board like a toggle).

        IO direction for GPIO 25 (out/in)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("k", on)

    def get_g_pio2525(self) -> Result:
        r"""GPIO25 (25): read whether it is on (no side effect).

        Wire: ``i\g\a\k?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("k", ["bool"])
