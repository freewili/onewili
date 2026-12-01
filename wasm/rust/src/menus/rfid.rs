//! RFID Functions menu - generated from fwMenuRFID. Do not edit.
//! Each method packs its args into a Vec<u8> and calls the host
//! import `ow_call(cmd_index, args, args_len, ret, ret_cap)` via
//! crate::transport::call - the firmware assembles/decodes the
//! wire command natively; there is no encoding/framing here.

use crate::transport::OwError;

pub struct Rfid<'a> {
    #[allow(dead_code)]
    pub(crate) t: &'a mut (),
}

impl<'a> Rfid<'a> {
    /// Enable Reader. Start or stop the 125 kHz carrier and tag reader. Wire: `w\p\r`
    pub fn enable_reader(&mut self, enable: i32) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(enable);
        let _r = crate::transport::call(534 /* CMD_WIRELESS_RFID_ENABLE_READER */, &a)?;
        Ok(())
    }

    /// Get Status. What the reader is doing, the card on the pad (or the one that left), and the measured field. Wire: `w\p\g`
    pub fn get_status(&mut self) -> Result<(i32, i32, i32, i32, i32, i32, i32, Vec<u8>), OwError> {
        let a = crate::transport::Args::new();
        let mut _r = crate::transport::call(529 /* CMD_WIRELESS_RFID_GET_STATUS */, &a)?;
        Ok((_r.i32(), _r.i32(), _r.i32(), _r.i32(), _r.i32(), _r.i32(), _r.i32(), _r.bytes()))
    }

    /// Read Tag. Block until one tag is decoded or the timeout expires. Wire: `w\p\t`
    pub fn read_tag(&mut self, timeout_ms: i32) -> Result<(i32, i32, Vec<u8>), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(timeout_ms);
        let mut _r = crate::transport::call(536 /* CMD_WIRELESS_RFID_READ_TAG */, &a)?;
        Ok((_r.i32(), _r.i32(), _r.bytes()))
    }

    /// Stream Tags. Push each decoded tag to the host as an event. Wire: `w\p\s`
    pub fn stream_tags(&mut self, enable: i32) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(enable);
        let _r = crate::transport::call(535 /* CMD_WIRELESS_RFID_STREAM_TAGS */, &a)?;
        Ok(())
    }

    /// Clear Stats. Cycle the field and zero the frame and tag counters. Wire: `w\p\c`
    pub fn clear_stats(&mut self) -> Result<(), OwError> {
        let a = crate::transport::Args::new();
        let _r = crate::transport::call(528 /* CMD_WIRELESS_RFID_CLEAR_STATS */, &a)?;
        Ok(())
    }

    /// Saved Credentials. Save, list, load, slot or compare a credential on the SD card. Wire: `w\p\y`
    pub fn save_credential(&mut self, verb: &str, name: &str, option: &str) -> Result<String, OwError> {
        let mut a = crate::transport::Args::new();
        a.str(verb);
        a.str(name);
        a.str(option);
        let mut _r = crate::transport::call(632 /* CMD_WIRELESS_RFID_SAVE_CREDENTIAL */, &a)?;
        Ok(_r.string())
    }

    /// Wave Scope. Dump the RFID wave (FSK tone, PSK phase, ASK envelope) and save the frame to SD as CSV. Wire: `w\p\e`
    pub fn wave_scope(&mut self, verb: &str, arg1: &str, arg2: &str) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.str(verb);
        a.str(arg1);
        a.str(arg2);
        let _r = crate::transport::call(624 /* CMD_WIRELESS_RFID_WAVE_SCOPE */, &a)?;
        Ok(())
    }

    /// Write Tag. Write a T5577/T5557: one 32-bit block (read back), or a credential/EM4100/config via w <mode>. Wire: `w\p\w`
    pub fn write_tag(&mut self, verb: &str, arg1: &str, arg2: &str, arg3: &str) -> Result<(i32, i32, i32, i32, i32, u32, u32, u32, u32, u32, u32, i32, i32, i32, String), OwError> {
        let mut a = crate::transport::Args::new();
        a.str(verb);
        a.str(arg1);
        a.str(arg2);
        a.str(arg3);
        let mut _r = crate::transport::call(538 /* CMD_WIRELESS_RFID_WRITE_TAG */, &a)?;
        Ok((_r.i32(), _r.i32(), _r.i32(), _r.i32(), _r.i32(), _r.u32(), _r.u32(), _r.u32(), _r.u32(), _r.u32(), _r.u32(), _r.i32(), _r.i32(), _r.i32(), _r.string()))
    }

    /// Write Tag Blind. Transmit one write frame and check nothing. Wire: `w\p\x`
    pub fn write_tag_blind(&mut self, block: i32, value: u32, password: &str) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(block);
        a.u32(value);
        a.str(password);
        let _r = crate::transport::call(627 /* CMD_WIRELESS_RFID_WRITE_TAG_BLIND */, &a)?;
        Ok(())
    }

    /// Read Block. Read one 32-bit block from a T5577/T5557 by direct access. Wire: `w\p\b`
    pub fn read_block(&mut self, block: i32, password: &str) -> Result<(i32, u32, i32, i32, i32, i32, i32), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(block);
        a.str(password);
        let mut _r = crate::transport::call(527 /* CMD_WIRELESS_RFID_READ_BLOCK */, &a)?;
        Ok((_r.i32(), _r.u32(), _r.i32(), _r.i32(), _r.i32(), _r.i32(), _r.i32()))
    }

    /// FSK read. Read an FSK tag (HID Prox, AWID, ioProx, Paradox, Pyramid, Destron) - the FSK stage of Read All, standalone. Wire: `w\p\f`
    pub fn fsk_read(&mut self, window_ms: i32) -> Result<(i32, i32, Vec<u8>), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(window_ms);
        let mut _r = crate::transport::call(625 /* CMD_WIRELESS_RFID_FSK_READ */, &a)?;
        Ok((_r.i32(), _r.i32(), _r.bytes()))
    }

    /// Verify Block. Read one block back and compare it with an expected value. Wire: `w\p\v`
    pub fn verify_block(&mut self, block: i32, expected: u32, password: &str) -> Result<(i32, u32, bool, i32, i32), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(block);
        a.u32(expected);
        a.str(password);
        let mut _r = crate::transport::call(626 /* CMD_WIRELESS_RFID_VERIFY_BLOCK */, &a)?;
        Ok((_r.i32(), _r.u32(), _r.u8() != 0, _r.i32(), _r.i32()))
    }

    /// PSK Read. Detect the PSK sub-carrier, demodulate it and identify the card. Wire: `w\p\p`
    pub fn psk_read(&mut self, window_ms: i32) -> Result<(i32, i32, i32, i32, i32, i32, i32, Vec<u8>), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(window_ms);
        let mut _r = crate::transport::call(629 /* CMD_WIRELESS_RFID_PSK_READ */, &a)?;
        Ok((_r.i32(), _r.i32(), _r.i32(), _r.i32(), _r.i32(), _r.i32(), _r.i32(), _r.bytes()))
    }

    /// Read All. Sweep ASK, then PSK, then FSK, and report the first format that decodes twice. Wire: `w\p\l`
    pub fn read_all(&mut self, verb: &str, cycle: i32) -> Result<String, OwError> {
        let mut a = crate::transport::Args::new();
        a.str(verb);
        a.i32(cycle);
        let mut _r = crate::transport::call(630 /* CMD_WIRELESS_RFID_READ_ALL */, &a)?;
        Ok(_r.string())
    }

    /// Emulate Tag. Emulate a credential to an external 125 kHz reader. Wire: `w\p\u`
    pub fn emulate(&mut self, verb: &str, name: &str) -> Result<String, OwError> {
        let mut a = crate::transport::Args::new();
        a.str(verb);
        a.str(name);
        let mut _r = crate::transport::call(537 /* CMD_WIRELESS_RFID_EMULATE */, &a)?;
        Ok(_r.string())
    }
}
