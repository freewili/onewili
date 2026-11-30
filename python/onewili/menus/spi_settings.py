"""SPI Settings menu - generated from fwMenuSPISettings. Do not edit."""
from __future__ import annotations

from result import Result

from .. import encoding
from ..menubase import MenuBase
from ..transport import Transport


class SPISettings(MenuBase):
    r"""SPI Settings (``i\e\s``)."""

    def frequency(self, value: int) -> Result:
        r"""Frequency.

        Wire: ``i\e\s\f``

        SPI clock frequency in Hz

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("f", [encoding.enc_int(value)], [])

    def chip_select_pin(self, value: int) -> Result:
        r"""Chip Select Pin.

        Wire: ``i\e\s\c``

        GPIO pin used as SPI chip select

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("c", [encoding.enc_int(value)], [])

    def data_bits(self, value: int) -> Result:
        r"""Data Bits.

        Wire: ``i\e\s\b``

        SPI data bits per transfer

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("b", [encoding.enc_int(value)], [])

    def c_pol(self) -> Result:
        r"""CPOL.

        Wire: ``i\e\s\p``

        SPI clock polarity

        Each call toggles the setting. ``set_c_pol(on)`` sets it and ``get_c_pol()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("p", [], [])

    def set_c_pol(self, on: bool) -> Result:
        r"""CPOL: switch it on (True) or off (False).

        Wire: ``i\e\s\p 1`` / ``i\e\s\p 0``, then ``i\e\s\p?`` to confirm the value took (saved on the board like a toggle).

        SPI clock polarity

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("p", on)

    def get_c_pol(self) -> Result:
        r"""CPOL: read whether it is on (no side effect).

        Wire: ``i\e\s\p?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("p", ["bool"])

    def c_pha(self) -> Result:
        r"""CPHA.

        Wire: ``i\e\s\a``

        SPI clock phase

        Each call toggles the setting. ``set_c_pha(on)`` sets it and ``get_c_pha()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("a", [], [])

    def set_c_pha(self, on: bool) -> Result:
        r"""CPHA: switch it on (True) or off (False).

        Wire: ``i\e\s\a 1`` / ``i\e\s\a 0``, then ``i\e\s\a?`` to confirm the value took (saved on the board like a toggle).

        SPI clock phase

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("a", on)

    def get_c_pha(self) -> Result:
        r"""CPHA: read whether it is on (no side effect).

        Wire: ``i\e\s\a?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("a", ["bool"])
