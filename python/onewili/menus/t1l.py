"""Ethernet 10BaseT1L menu - generated from fwMenuT1L. Do not edit."""
from __future__ import annotations

from result import Result

from .. import encoding
from ..menubase import MenuBase
from ..transport import Transport


class T1L(MenuBase):
    r"""Ethernet 10BaseT1L (``i\t``)."""

    def t1l_status(self) -> Result:
        r"""Status.

        Wire: ``i\t\s``

        Prints one line of key=value T1L engine status: state link sqi mse phyid prot t1lTx t1lTxDrop t1lRx t1lRxDrop spiErr faults lastErr rxCrc rxDropFull, then diagnostic keys, then bridge (1 while the NCM<->T1L bridge forwards). sqi is 0..7 (7 best, -1 without link); phyid reads 0283BC91 on a live ADIN1110; prot is the CONFIG0.PROTE strap; rxCrc/rxDropFull are the chip's own MAC counters. Wire-parseable, append-only

        Returns:
            Result: Ok(status: str) or Err(message).
        """
        return self._call("s", [], ["str"])

    def t1l_link_status(self) -> Result:
        r"""Link Status.

        Wire: ``i\t\k``

        Reports the T1L link (up while running with the PHY linked), the engine state name, the signal quality index (0..7, -1 without link) and whether the NCM<->T1L bridge is on

        Returns:
            Result: Ok(info: str) or Err(message).
        """
        return self._call("k", [], ["str"])

    def t1l_reinit(self) -> Result:
        r"""Reinit PHY.

        Wire: ``i\t\i``

        Requests a full reinit: reset pulse, identity check and configuration with the current 2.4 V and Role settings. Also clears the fault retry budget. Needs Enable on; bring-up still waits for the IO-header rail (zone 6)

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("i", [], [])

    def t1l_clear_counters(self) -> Result:
        r"""Clear Counters.

        Wire: ``i\t\c``

        Zeros the T1L TX/RX/drop/error counters. The engine state, link and the chip's own MAC counters are unaffected

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("c", [], [])

    def t1l_register_read(self, mms: int, address: int) -> Result:
        r"""Register Read.

        Wire: ``i\t\g``

        Reads one 32-bit ADIN1110 register over the OPEN Alliance SPI protocol: MMS 0 is control/status (PHYID at 1, CONFIG0 at 4, STATUS0 at 8), MMS 1 the MAC (statistics counters at A0..AD). Requires the part to be configured or running

        Hex MMS, Hex Register Address (e.g. 0 1 = PHYID)

        Args:
            mms: mms (hex8).
            address: address (hex16).

        Returns:
            Result: Ok(value: int) or Err(message).
        """
        return self._call("g", [encoding.enc_hex(mms, 2), encoding.enc_hex(address, 4)], ["hex"])

    def t1l_phy_read(self, device: int, register: int) -> Result:
        r"""PHY Read.

        Wire: ``i\t\r``

        Reads one 16-bit PHY register through the ADIN1110's clause-45 MDIO bridge: device 1 PMA/PMD, 3 PCS, 7 autonegotiation, 1E vendor. Requires the part to be configured or running

        Hex MMD device, Hex Register (e.g. 1 830B = MSE)

        Args:
            device: device (hex8).
            register: register (hex16).

        Returns:
            Result: Ok(value: int) or Err(message).
        """
        return self._call("r", [encoding.enc_hex(device, 2), encoding.enc_hex(register, 4)], ["hex"])

    def t1l_phy_write(self, device: int, register: int, value: int) -> Result:
        r"""PHY Write.

        Wire: ``i\t\w``

        Writes one 16-bit PHY register through the clause-45 MDIO bridge and reads it back. A development escape hatch: it can drop the link; Reinit returns to the configured state

        Hex MMD device, Hex Register, Hex Value

        Args:
            device: device (hex8).
            register: register (hex16).
            value: value (hex16).

        Returns:
            Result: Ok(readback: int) or Err(message).
        """
        return self._call("w", [encoding.enc_hex(device, 2), encoding.enc_hex(register, 4), encoding.enc_hex(value, 4)], ["hex"])

    def t1l_loopback_test(self, frames: int) -> Result:
        r"""Loopback Test.

        Wire: ``i\t\l``

        Puts the PHY in PMA local loopback, sends recognizable test frames (sizes cycling 60..1514) through the normal SPI data path and checks each comes back byte for byte, then reinitializes. Needs no cable, and the pair must be quiet: a running link partner keeps the loopback from training (disable or unplug it first). Drops any live link for about a second

        Frames to loop back (1..100, default 8)

        Args:
            frames: frames (dec).

        Returns:
            Result: Ok(result: str) or Err(message).
        """
        return self._call("l", [encoding.enc_int(frames)], ["str"])

    def t1l_send_test_frames(self, count: int, size: int) -> Result:
        r"""Send Test Frames.

        Wire: ``i\t\x``

        Sends broadcast test frames (EtherType 0x88B5, payload 'FreeWili T1L test' + sequence number + a byte pattern up to Size) onto the T1L wire, paced by the engine's TX credits; the link partner's t1lRx counter shows them

        Frame count (1..1000, default 10), optional size (60..1514, default 60)

        Args:
            count: count (dec).
            size: size (dec).

        Returns:
            Result: Ok(result: str) or Err(message).
        """
        return self._call("x", [encoding.enc_int(count), encoding.enc_int(size)], ["str"])

    def enable(self) -> Result:
        r"""Enable.

        Wire: ``i\t\e``

        When on, the T1L engine brings the ADIN1110 up whenever the IO-header rail is powered and keeps it serviced; when off, the part is held in reset and the header pins are released. On a FreeWili 2 with no Orca fitted the engine gives up quietly after its retries

        Each call toggles the setting. ``set_enable(on)`` sets it and ``get_enable()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("e", [], [])

    def set_enable(self, on: bool) -> Result:
        r"""Enable: switch it on (True) or off (False).

        Wire: ``i\t\e 1`` / ``i\t\e 0``, then ``i\t\e?`` to confirm the value took (saved on the board like a toggle).

        When on, the T1L engine brings the ADIN1110 up whenever the IO-header rail is powered and keeps it serviced; when off, the part is held in reset and the header pins are released. On a FreeWili 2 with no Orca fitted the engine gives up quietly after its retries

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("e", on)

    def get_enable(self) -> Result:
        r"""Enable: read whether it is on (no side effect).

        Wire: ``i\t\e?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("e", ["bool"])

    def high_amplitude(self) -> Result:
        r"""High Amplitude.

        Wire: ``i\t\v``

        When on, autonegotiation advertises and requests the 2.4 Vpp transmit level (longer reach; used only if the link partner is 2.4 V capable too). Off runs the standard 1.0 Vpp level. Applied by a reinit

        Each call toggles the setting. ``set_high_amplitude(on)`` sets it and ``get_high_amplitude()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("v", [], [])

    def set_high_amplitude(self, on: bool) -> Result:
        r"""High Amplitude: switch it on (True) or off (False).

        Wire: ``i\t\v 1`` / ``i\t\v 0``, then ``i\t\v?`` to confirm the value took (saved on the board like a toggle).

        When on, autonegotiation advertises and requests the 2.4 Vpp transmit level (longer reach; used only if the link partner is 2.4 V capable too). Off runs the standard 1.0 Vpp level. Applied by a reinit

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("v", on)

    def get_high_amplitude(self) -> Result:
        r"""High Amplitude: read whether it is on (no side effect).

        Wire: ``i\t\v?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("v", ["bool"])

    def role(self, value: int) -> Result:
        r"""Role.

        Wire: ``i\t\m``

        Leader/follower preference advertised in autonegotiation: auto keeps the PHY's default, leader or follower states a preference (a link still forms when both ends prefer the same role). Applied by a reinit

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("m", [encoding.enc_int(value)], [])

    def bridge(self) -> Result:
        r"""Bridge.

        Wire: ``i\t\b``

        When on, host USB network adapter (NCM) frames forward to the T1L wire and T1L frames forward to the host (the board's own TCP/IP on the USB adapter and on T1L steps aside), and the host adapter's link mirrors the T1L link. One bridge at a time: turning this on turns the 10BaseT1S menu's Bridge off. Needs Enable on. Always off after a reboot

        Each call toggles the setting. ``set_bridge(on)`` sets it and ``get_bridge()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("b", [], [])

    def set_bridge(self, on: bool) -> Result:
        r"""Bridge: switch it on (True) or off (False).

        Wire: ``i\t\b 1`` / ``i\t\b 0``, then ``i\t\b?`` to confirm the value took (saved on the board like a toggle).

        When on, host USB network adapter (NCM) frames forward to the T1L wire and T1L frames forward to the host (the board's own TCP/IP on the USB adapter and on T1L steps aside), and the host adapter's link mirrors the T1L link. One bridge at a time: turning this on turns the 10BaseT1S menu's Bridge off. Needs Enable on. Always off after a reboot

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("b", on)

    def get_bridge(self) -> Result:
        r"""Bridge: read whether it is on (no side effect).

        Wire: ``i\t\b?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("b", ["bool"])
