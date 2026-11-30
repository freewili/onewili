"""UART Settings menu - generated from fwMenuUARTSettings. Do not edit."""
from __future__ import annotations

from result import Result

from .. import encoding
from ..menubase import MenuBase
from ..transport import Transport


class UARTSettings(MenuBase):
    r"""UART Settings (``h\s\u``)."""

    def baud_rate(self, value: int) -> Result:
        r"""Baud Rate.

        Wire: ``h\s\u\f``

        UART baud rate in bits per second

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("f", [encoding.enc_int(value)], [])

    def r_ts_hand_shaking(self) -> Result:
        r"""RTS Hand Shaking.

        Wire: ``h\s\u\r``

        Enable RTS hardware handshaking

        Each call toggles the setting. ``set_r_ts_hand_shaking(on)`` sets it and ``get_r_ts_hand_shaking()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("r", [], [])

    def set_r_ts_hand_shaking(self, on: bool) -> Result:
        r"""RTS Hand Shaking: switch it on (True) or off (False).

        Wire: ``h\s\u\r 1`` / ``h\s\u\r 0``, then ``h\s\u\r?`` to confirm the value took (saved on the board like a toggle).

        Enable RTS hardware handshaking

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("r", on)

    def get_r_ts_hand_shaking(self) -> Result:
        r"""RTS Hand Shaking: read whether it is on (no side effect).

        Wire: ``h\s\u\r?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("r", ["bool"])

    def c_ts_hand_shaking(self) -> Result:
        r"""CTS Hand Shaking.

        Wire: ``h\s\u\c``

        Enable CTS hardware handshaking

        Each call toggles the setting. ``set_c_ts_hand_shaking(on)`` sets it and ``get_c_ts_hand_shaking()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("c", [], [])

    def set_c_ts_hand_shaking(self, on: bool) -> Result:
        r"""CTS Hand Shaking: switch it on (True) or off (False).

        Wire: ``h\s\u\c 1`` / ``h\s\u\c 0``, then ``h\s\u\c?`` to confirm the value took (saved on the board like a toggle).

        Enable CTS hardware handshaking

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("c", on)

    def get_c_ts_hand_shaking(self) -> Result:
        r"""CTS Hand Shaking: read whether it is on (no side effect).

        Wire: ``h\s\u\c?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("c", ["bool"])

    def data_bits(self, value: int) -> Result:
        r"""Data Bits.

        Wire: ``h\s\u\b``

        UART data bits

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("b", [encoding.enc_int(value)], [])

    def parity(self, value: int) -> Result:
        r"""Parity.

        Wire: ``h\s\u\p``

        UART parity mode

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("p", [encoding.enc_int(value)], [])

    def stop_bits(self, value: int) -> Result:
        r"""Stop Bits.

        Wire: ``h\s\u\s``

        UART stop bits

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("s", [encoding.enc_int(value)], [])

    def module(self, value: int) -> Result:
        r"""Module.

        Wire: ``h\s\u\m``

        Which UART module handles the port

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("m", [encoding.enc_int(value)], [])
