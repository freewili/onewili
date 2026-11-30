"""Wifi Settings menu - generated from fwMenuWifiSettings. Do not edit."""
from __future__ import annotations

from result import Result

from .. import encoding
from ..menubase import MenuBase
from ..transport import Transport


class WifiSettings(MenuBase):
    r"""Wifi Settings (``w\w\e``)."""

    def enable_station_mode(self) -> Result:
        r"""Enable Station Mode.

        Wire: ``w\w\e\s``

        Connect the device to an existing Wi-Fi network in station mode, or disconnect from it

        Each call toggles the setting. ``set_enable_station_mode(on)`` sets it and ``get_enable_station_mode()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("s", [], [])

    def set_enable_station_mode(self, on: bool) -> Result:
        r"""Enable Station Mode: switch it on (True) or off (False).

        Wire: ``w\w\e\s 1`` / ``w\w\e\s 0``, then ``w\w\e\s?`` to confirm the value took (saved on the board like a toggle).

        Connect the device to an existing Wi-Fi network in station mode, or disconnect from it

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("s", on)

    def get_enable_station_mode(self) -> Result:
        r"""Enable Station Mode: read whether it is on (no side effect).

        Wire: ``w\w\e\s?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("s", ["bool"])

    def s_sid_for_station_mode(self, value: str) -> Result:
        r"""SSID for Station Mode.

        Wire: ``w\w\e\e``

        Set the name (SSID) of the Wi-Fi network to join in station mode

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("e", [encoding.enc_str(value)], [])

    def password_for_station_mode(self, value: str) -> Result:
        r"""Password for Station Mode.

        Wire: ``w\w\e\p``

        Set the password used to join the Wi-Fi network in station mode

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("p", [encoding.enc_str(value)], [])

    def enable_ap_mode(self) -> Result:
        r"""Enable AP Mode.

        Wire: ``w\w\e\a``

        Turn the device's own Wi-Fi access point on or off

        Each call toggles the setting. ``set_enable_ap_mode(on)`` sets it and ``get_enable_ap_mode()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("a", [], [])

    def set_enable_ap_mode(self, on: bool) -> Result:
        r"""Enable AP Mode: switch it on (True) or off (False).

        Wire: ``w\w\e\a 1`` / ``w\w\e\a 0``, then ``w\w\e\a?`` to confirm the value took (saved on the board like a toggle).

        Turn the device's own Wi-Fi access point on or off

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("a", on)

    def get_enable_ap_mode(self) -> Result:
        r"""Enable AP Mode: read whether it is on (no side effect).

        Wire: ``w\w\e\a?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("a", ["bool"])

    def a_p_auth(self, value: int) -> Result:
        r"""AP Auth.

        Wire: ``w\w\e\u``

        Choose the Wi-Fi security type used by the device's own access point

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("u", [encoding.enc_int(value)], [])

    def a_p_hide_ssid(self) -> Result:
        r"""AP hide SSID.

        Wire: ``w\w\e\i``

        Hide the access point's network name (SSID) so it isn't broadcast to nearby devices

        Each call toggles the setting. ``set_a_p_hide_ssid(on)`` sets it and ``get_a_p_hide_ssid()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("i", [], [])

    def set_a_p_hide_ssid(self, on: bool) -> Result:
        r"""AP hide SSID: switch it on (True) or off (False).

        Wire: ``w\w\e\i 1`` / ``w\w\e\i 0``, then ``w\w\e\i?`` to confirm the value took (saved on the board like a toggle).

        Hide the access point's network name (SSID) so it isn't broadcast to nearby devices

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("i", on)

    def get_a_p_hide_ssid(self) -> Result:
        r"""AP hide SSID: read whether it is on (no side effect).

        Wire: ``w\w\e\i?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("i", ["bool"])

    def s_sid_for_ap(self, value: str) -> Result:
        r"""SSID for AP.

        Wire: ``w\w\e\g``

        Set the network name (SSID) broadcast by the device's own access point

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("g", [encoding.enc_str(value)], [])

    def password_for_ap(self, value: str) -> Result:
        r"""Password for AP.

        Wire: ``w\w\e\x``

        Set the password required to join the device's own access point

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("x", [encoding.enc_str(value)], [])
