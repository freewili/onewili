"""Bluetooth Settings menu - generated from fwMenuBLESettings. Do not edit."""
from __future__ import annotations

from result import Result

from .. import encoding
from ..menubase import MenuBase
from ..transport import Transport


class BLESettings(MenuBase):
    r"""Bluetooth Settings (``w\b\b``)."""

    def enable_bt(self) -> Result:
        r"""Enable BT.

        Wire: ``w\b\b\s``

        Turn Bluetooth LE on or off

        Each call toggles the setting. ``set_enable_bt(on)`` sets it and ``get_enable_bt()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("s", [], [])

    def set_enable_bt(self, on: bool) -> Result:
        r"""Enable BT: switch it on (True) or off (False).

        Wire: ``w\b\b\s 1`` / ``w\b\b\s 0``, then ``w\b\b\s?`` to confirm the value took (saved on the board like a toggle).

        Turn Bluetooth LE on or off

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("s", on)

    def get_enable_bt(self) -> Result:
        r"""Enable BT: read whether it is on (no side effect).

        Wire: ``w\b\b\s?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("s", ["bool"])

    def b_t_terminal(self) -> Result:
        r"""BT <-> Terminal.

        Wire: ``w\b\b\t``

        Shown in Bluetooth LE status, but not currently used: the firmware always follows the Enable BT setting instead

        Each call toggles the setting. ``set_b_t_terminal(on)`` sets it and ``get_b_t_terminal()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("t", [], [])

    def set_b_t_terminal(self, on: bool) -> Result:
        r"""BT <-> Terminal: switch it on (True) or off (False).

        Wire: ``w\b\b\t 1`` / ``w\b\b\t 0``, then ``w\b\b\t?`` to confirm the value took (saved on the board like a toggle).

        Shown in Bluetooth LE status, but not currently used: the firmware always follows the Enable BT setting instead

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("t", on)

    def get_b_t_terminal(self) -> Result:
        r"""BT <-> Terminal: read whether it is on (no side effect).

        Wire: ``w\b\b\t?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("t", ["bool"])

    def b_t_advert_name(self, value: str) -> Result:
        r"""BT Advert Name.

        Wire: ``w\b\b\a``

        Set the name the device advertises over Bluetooth LE

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("a", [encoding.enc_str(value)], [])
