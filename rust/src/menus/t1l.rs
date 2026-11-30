//! Ethernet 10BaseT1L menu - generated from fwMenuT1L. Do not edit.

use crate::encoding;
use crate::transport::{OwError, Transport};

pub struct T1l<'a> {
    pub(crate) t: &'a mut Transport,
}

impl<'a> T1l<'a> {
    /// Status. Prints one line of key=value T1L engine status: state link sqi mse phyid prot t1lTx t1lTxDrop t1lRx t1lRxDrop spiErr faults lastErr rxCrc rxDropFull, then diagnostic keys, then bridge (1 while the NCM<->T1L bridge forwards). sqi is 0..7 (7 best, -1 without link); phyid reads 0283BC91 on a live ADIN1110; prot is the CONFIG0.PROTE strap; rxCrc/rxDropFull are the chip's own MAC counters. Wire-parseable, append-only. Wire: `i\t\s`
    pub fn t1l_status(&mut self) -> Result<String, OwError> {
        let cmd = String::from("i\\t\\s");
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let status = encoding::rest_str(&mut toks);
        Ok(status)
    }

    /// Link Status. Reports the T1L link (up while running with the PHY linked), the engine state name, the signal quality index (0..7, -1 without link) and whether the NCM<->T1L bridge is on. Wire: `i\t\k`
    pub fn t1l_link_status(&mut self) -> Result<String, OwError> {
        let cmd = String::from("i\\t\\k");
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let info = encoding::rest_str(&mut toks);
        Ok(info)
    }

    /// Reinit PHY. Requests a full reinit: reset pulse, identity check and configuration with the current 2.4 V and Role settings. Also clears the fault retry budget. Needs Enable on; bring-up still waits for the IO-header rail (zone 6). Wire: `i\t\i`
    pub fn t1l_reinit(&mut self) -> Result<(), OwError> {
        let cmd = String::from("i\\t\\i");
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Clear Counters. Zeros the T1L TX/RX/drop/error counters. The engine state, link and the chip's own MAC counters are unaffected. Wire: `i\t\c`
    pub fn t1l_clear_counters(&mut self) -> Result<(), OwError> {
        let cmd = String::from("i\\t\\c");
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Register Read. Reads one 32-bit ADIN1110 register over the OPEN Alliance SPI protocol: MMS 0 is control/status (PHYID at 1, CONFIG0 at 4, STATUS0 at 8), MMS 1 the MAC (statistics counters at A0..AD). Requires the part to be configured or running. Wire: `i\t\g`
    pub fn t1l_register_read(&mut self, mms: u8, address: u32) -> Result<u32, OwError> {
        let mut cmd = String::from("i\\t\\g");
        encoding::push_hex(&mut cmd, mms as u64, 2);
        encoding::push_hex(&mut cmd, address as u64, 4);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let value = encoding::tok_hex(&mut toks)? as u32;
        Ok(value)
    }

    /// PHY Read. Reads one 16-bit PHY register through the ADIN1110's clause-45 MDIO bridge: device 1 PMA/PMD, 3 PCS, 7 autonegotiation, 1E vendor. Requires the part to be configured or running. Wire: `i\t\r`
    pub fn t1l_phy_read(&mut self, device: u8, register: u32) -> Result<u32, OwError> {
        let mut cmd = String::from("i\\t\\r");
        encoding::push_hex(&mut cmd, device as u64, 2);
        encoding::push_hex(&mut cmd, register as u64, 4);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let value = encoding::tok_hex(&mut toks)? as u32;
        Ok(value)
    }

    /// PHY Write. Writes one 16-bit PHY register through the clause-45 MDIO bridge and reads it back. A development escape hatch: it can drop the link; Reinit returns to the configured state. Wire: `i\t\w`
    pub fn t1l_phy_write(&mut self, device: u8, register: u32, value: u32) -> Result<u32, OwError> {
        let mut cmd = String::from("i\\t\\w");
        encoding::push_hex(&mut cmd, device as u64, 2);
        encoding::push_hex(&mut cmd, register as u64, 4);
        encoding::push_hex(&mut cmd, value as u64, 4);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let readback = encoding::tok_hex(&mut toks)? as u32;
        Ok(readback)
    }

    /// Loopback Test. Puts the PHY in PMA local loopback, sends recognizable test frames (sizes cycling 60..1514) through the normal SPI data path and checks each comes back byte for byte, then reinitializes. Needs no cable, and the pair must be quiet: a running link partner keeps the loopback from training (disable or unplug it first). Drops any live link for about a second. Wire: `i\t\l`
    pub fn t1l_loopback_test(&mut self, frames: i32) -> Result<String, OwError> {
        let mut cmd = String::from("i\\t\\l");
        encoding::push_int(&mut cmd, frames as i64);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let result = encoding::rest_str(&mut toks);
        Ok(result)
    }

    /// Send Test Frames. Sends broadcast test frames (EtherType 0x88B5, payload 'FreeWili T1L test' + sequence number + a byte pattern up to Size) onto the T1L wire, paced by the engine's TX credits; the link partner's t1lRx counter shows them. Wire: `i\t\x`
    pub fn t1l_send_test_frames(&mut self, count: i32, size: i32) -> Result<String, OwError> {
        let mut cmd = String::from("i\\t\\x");
        encoding::push_int(&mut cmd, count as i64);
        encoding::push_int(&mut cmd, size as i64);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let result = encoding::rest_str(&mut toks);
        Ok(result)
    }

    /// Enable. When on, the T1L engine brings the ADIN1110 up whenever the IO-header rail is powered and keeps it serviced; when off, the part is held in reset and the header pins are released. On a FreeWili 2 with no Orca fitted the engine gives up quietly after its retries. Wire: `i\t\e`
    pub fn enable(&mut self) -> Result<(), OwError> {
        let cmd = String::from("i\\t\\e");
        self.t.call(&cmd)?;
        Ok(())
    }

    /// High Amplitude. When on, autonegotiation advertises and requests the 2.4 Vpp transmit level (longer reach; used only if the link partner is 2.4 V capable too). Off runs the standard 1.0 Vpp level. Applied by a reinit. Wire: `i\t\v`
    pub fn high_amplitude(&mut self) -> Result<(), OwError> {
        let cmd = String::from("i\\t\\v");
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Role. Leader/follower preference advertised in autonegotiation: auto keeps the PHY's default, leader or follower states a preference (a link still forms when both ends prefer the same role). Applied by a reinit. Wire: `i\t\m`
    pub fn role(&mut self, value: i32) -> Result<(), OwError> {
        let mut cmd = String::from("i\\t\\m");
        encoding::push_int(&mut cmd, value as i64);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Bridge. When on, host USB network adapter (NCM) frames forward to the T1L wire and T1L frames forward to the host (the board's own TCP/IP on the USB adapter and on T1L steps aside), and the host adapter's link mirrors the T1L link. One bridge at a time: turning this on turns the 10BaseT1S menu's Bridge off. Needs Enable on. Always off after a reboot. Wire: `i\t\b`
    pub fn bridge(&mut self) -> Result<(), OwError> {
        let cmd = String::from("i\\t\\b");
        self.t.call(&cmd)?;
        Ok(())
    }
}
