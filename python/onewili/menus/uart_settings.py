"""UART Settings menu - generated from fwMenuUARTSettings. Do not edit."""
from __future__ import annotations

from result import Result

from .. import encoding
from ..menubase import MenuBase
from ..transport import Transport


class UARTSettings(MenuBase):
    r"""UART Settings (``i\u\s``)."""

    def baud_rate(self, value: int) -> Result:
        r"""Baud Rate.

        Wire: ``i\u\s\f``

        UART baud rate in bits per second

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("f", [encoding.enc_int(value)], [])

    def r_ts_hand_shaking(self) -> Result:
        r"""RTS Hand Shaking.

        Wire: ``i\u\s\r``

        Enable RTS hardware handshaking

        Each call toggles the setting. ``set_r_ts_hand_shaking(on)`` sets it and ``get_r_ts_hand_shaking()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("r", [], [])

    def set_r_ts_hand_shaking(self, on: bool) -> Result:
        r"""RTS Hand Shaking: switch it on (True) or off (False).

        Wire: ``i\u\s\r 1`` / ``i\u\s\r 0``, then ``i\u\s\r?`` to confirm the value took (saved on the board like a toggle).

        Enable RTS hardware handshaking

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("r", on)

    def get_r_ts_hand_shaking(self) -> Result:
        r"""RTS Hand Shaking: read whether it is on (no side effect).

        Wire: ``i\u\s\r?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("r", ["bool"])

    def c_ts_hand_shaking(self) -> Result:
        r"""CTS Hand Shaking.

        Wire: ``i\u\s\c``

        Enable CTS hardware handshaking

        Each call toggles the setting. ``set_c_ts_hand_shaking(on)`` sets it and ``get_c_ts_hand_shaking()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("c", [], [])

    def set_c_ts_hand_shaking(self, on: bool) -> Result:
        r"""CTS Hand Shaking: switch it on (True) or off (False).

        Wire: ``i\u\s\c 1`` / ``i\u\s\c 0``, then ``i\u\s\c?`` to confirm the value took (saved on the board like a toggle).

        Enable CTS hardware handshaking

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("c", on)

    def get_c_ts_hand_shaking(self) -> Result:
        r"""CTS Hand Shaking: read whether it is on (no side effect).

        Wire: ``i\u\s\c?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("c", ["bool"])

    def data_bits(self, value: int) -> Result:
        r"""Data Bits.

        Wire: ``i\u\s\b``

        UART data bits

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("b", [encoding.enc_int(value)], [])

    def parity(self, value: int) -> Result:
        r"""Parity.

        Wire: ``i\u\s\p``

        UART parity mode

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("p", [encoding.enc_int(value)], [])

    def stop_bits(self, value: int) -> Result:
        r"""Stop Bits.

        Wire: ``i\u\s\s``

        UART stop bits

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("s", [encoding.enc_int(value)], [])

    def module(self, value: int) -> Result:
        r"""Module.

        Wire: ``i\u\s\m``

        Which UART module handles the port

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("m", [encoding.enc_int(value)], [])
