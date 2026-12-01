//! RFID Functions menu - generated from fwMenuRFID. Do not edit.

use crate::encoding;
use crate::transport::{OwError, Transport};

pub struct Rfid<'a> {
    pub(crate) t: &'a mut Transport,
}

impl<'a> Rfid<'a> {
    /// Enable Reader. Start or stop the 125 kHz carrier and tag reader. Wire: `w\p\r`
    pub fn enable_reader(&mut self, enable: i32) -> Result<(), OwError> {
        let mut cmd = String::from("w\\p\\r");
        encoding::push_int(&mut cmd, enable as i64);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Get Status. What the reader is doing, the card on the pad (or the one that left), and the measured field. Wire: `w\p\g`
    pub fn get_status(&mut self) -> Result<(i32, i32, i32, i32, i32, i32, i32, Vec<u8>), OwError> {
        let cmd = String::from("w\\p\\g");
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let reader = encoding::tok_int(&mut toks)? as i32;
        let card = encoding::tok_int(&mut toks)? as i32;
        let format = encoding::tok_int(&mut toks)? as i32;
        let fc_cn = encoding::tok_int(&mut toks)? as i32;
        let facility = encoding::tok_int(&mut toks)? as i32;
        let card_number = encoding::tok_int(&mut toks)? as i32;
        let field_hz = encoding::tok_int(&mut toks)? as i32;
        let id = encoding::rest_bytes(&mut toks)?;
        Ok((reader, card, format, fc_cn, facility, card_number, field_hz, id))
    }

    /// Read Tag. Block until one tag is decoded or the timeout expires. Wire: `w\p\t`
    pub fn read_tag(&mut self, timeout_ms: i32) -> Result<(i32, i32, Vec<u8>), OwError> {
        let mut cmd = String::from("w\\p\\t");
        encoding::push_int(&mut cmd, timeout_ms as i64);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let format = encoding::tok_int(&mut toks)? as i32;
        let modulation = encoding::tok_int(&mut toks)? as i32;
        let id = encoding::rest_bytes(&mut toks)?;
        Ok((format, modulation, id))
    }

    /// Stream Tags. Push each decoded tag to the host as an event. Wire: `w\p\s`
    pub fn stream_tags(&mut self, enable: i32) -> Result<(), OwError> {
        let mut cmd = String::from("w\\p\\s");
        encoding::push_int(&mut cmd, enable as i64);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Clear Stats. Cycle the field and zero the frame and tag counters. Wire: `w\p\c`
    pub fn clear_stats(&mut self) -> Result<(), OwError> {
        let cmd = String::from("w\\p\\c");
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Saved Credentials. Save, list, load, slot or compare a credential on the SD card. Wire: `w\p\y`
    pub fn save_credential(&mut self, verb: &str, name: &str, option: &str) -> Result<String, OwError> {
        let mut cmd = String::from("w\\p\\y");
        encoding::push_str(&mut cmd, verb);
        encoding::push_str(&mut cmd, name);
        encoding::push_str(&mut cmd, option);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let result = encoding::rest_str(&mut toks);
        Ok(result)
    }

    /// Wave Scope. Dump the RFID wave (FSK tone, PSK phase, ASK envelope) and save the frame to SD as CSV. Wire: `w\p\e`
    pub fn wave_scope(&mut self, verb: &str, arg1: &str, arg2: &str) -> Result<(), OwError> {
        let mut cmd = String::from("w\\p\\e");
        encoding::push_str(&mut cmd, verb);
        encoding::push_str(&mut cmd, arg1);
        encoding::push_str(&mut cmd, arg2);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Write Tag. Write a T5577/T5557: one 32-bit block (read back), or a credential/EM4100/config via w <mode>. Wire: `w\p\w`
    pub fn write_tag(&mut self, verb: &str, arg1: &str, arg2: &str, arg3: &str) -> Result<(i32, i32, i32, i32, i32, u32, u32, u32, u32, u32, u32, i32, i32, i32, String), OwError> {
        let mut cmd = String::from("w\\p\\w");
        encoding::push_str(&mut cmd, verb);
        encoding::push_str(&mut cmd, arg1);
        encoding::push_str(&mut cmd, arg2);
        encoding::push_str(&mut cmd, arg3);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let mode = encoding::tok_int(&mut toks)? as i32;
        let format = encoding::tok_int(&mut toks)? as i32;
        let block = encoding::tok_int(&mut toks)? as i32;
        let blocks = encoding::tok_int(&mut toks)? as i32;
        let needed = encoding::tok_int(&mut toks)? as i32;
        let wrote = encoding::tok_hex(&mut toks)? as u32;
        let read = encoding::tok_hex(&mut toks)? as u32;
        let word0 = encoding::tok_hex(&mut toks)? as u32;
        let word1 = encoding::tok_hex(&mut toks)? as u32;
        let word2 = encoding::tok_hex(&mut toks)? as u32;
        let word3 = encoding::tok_hex(&mut toks)? as u32;
        let result = encoding::tok_int(&mut toks)? as i32;
        let status = encoding::tok_int(&mut toks)? as i32;
        let reason = encoding::tok_int(&mut toks)? as i32;
        let id = encoding::rest_str(&mut toks);
        Ok((mode, format, block, blocks, needed, wrote, read, word0, word1, word2, word3, result, status, reason, id))
    }

    /// Write Tag Blind. Transmit one write frame and check nothing. Wire: `w\p\x`
    pub fn write_tag_blind(&mut self, block: i32, value: u32, password: u32) -> Result<(), OwError> {
        let mut cmd = String::from("w\\p\\x");
        encoding::push_int(&mut cmd, block as i64);
        encoding::push_hex(&mut cmd, value as u64, 1);
        encoding::push_hex(&mut cmd, password as u64, 1);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Read Block. Read one 32-bit block from a T5577/T5557 by direct access. Wire: `w\p\b`
    pub fn read_block(&mut self, block: i32, password: u32) -> Result<(i32, u32, i32, i32, i32, i32, i32), OwError> {
        let mut cmd = String::from("w\\p\\b");
        encoding::push_int(&mut cmd, block as i64);
        encoding::push_hex(&mut cmd, password as u64, 1);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let block = encoding::tok_int(&mut toks)? as i32;
        let value = encoding::tok_hex(&mut toks)? as u32;
        let rate = encoding::tok_int(&mut toks)? as i32;
        let line_code = encoding::tok_int(&mut toks)? as i32;
        let repeats = encoding::tok_int(&mut toks)? as i32;
        let cells = encoding::tok_int(&mut toks)? as i32;
        let attempts = encoding::tok_int(&mut toks)? as i32;
        Ok((block, value, rate, line_code, repeats, cells, attempts))
    }

    /// FSK read. Read an FSK tag (HID Prox, AWID, ioProx, Paradox, Pyramid, Destron) - the FSK stage of Read All, standalone. Wire: `w\p\f`
    pub fn fsk_read(&mut self, window_ms: i32) -> Result<(i32, i32, Vec<u8>), OwError> {
        let mut cmd = String::from("w\\p\\f");
        encoding::push_int(&mut cmd, window_ms as i64);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let format = encoding::tok_int(&mut toks)? as i32;
        let modulation = encoding::tok_int(&mut toks)? as i32;
        let id = encoding::rest_bytes(&mut toks)?;
        Ok((format, modulation, id))
    }

    /// Verify Block. Read one block back and compare it with an expected value. Wire: `w\p\v`
    pub fn verify_block(&mut self, block: i32, expected: u32, password: u32) -> Result<(i32, u32, bool, i32, i32), OwError> {
        let mut cmd = String::from("w\\p\\v");
        encoding::push_int(&mut cmd, block as i64);
        encoding::push_hex(&mut cmd, expected as u64, 1);
        encoding::push_hex(&mut cmd, password as u64, 1);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let block = encoding::tok_int(&mut toks)? as i32;
        let value = encoding::tok_hex(&mut toks)? as u32;
        let match_ = encoding::tok_bool(&mut toks)?;
        let rate = encoding::tok_int(&mut toks)? as i32;
        let repeats = encoding::tok_int(&mut toks)? as i32;
        Ok((block, value, match_, rate, repeats))
    }

    /// PSK Read. Detect the PSK sub-carrier, demodulate it and identify the card. Wire: `w\p\p`
    pub fn psk_read(&mut self, window_ms: i32) -> Result<(i32, i32, i32, i32, i32, i32, i32, Vec<u8>), OwError> {
        let mut cmd = String::from("w\\p\\p");
        encoding::push_int(&mut cmd, window_ms as i64);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let format = encoding::tok_int(&mut toks)? as i32;
        let sub_carrier = encoding::tok_int(&mut toks)? as i32;
        let rate = encoding::tok_int(&mut toks)? as i32;
        let lock_permille = encoding::tok_int(&mut toks)? as i32;
        let confidence = encoding::tok_int(&mut toks)? as i32;
        let facility = encoding::tok_int(&mut toks)? as i32;
        let card_number = encoding::tok_int(&mut toks)? as i32;
        let id = encoding::rest_bytes(&mut toks)?;
        Ok((format, sub_carrier, rate, lock_permille, confidence, facility, card_number, id))
    }

    /// Read All. Sweep ASK, then PSK, then FSK, and report the first format that decodes twice. Wire: `w\p\l`
    pub fn read_all(&mut self, verb: &str, cycle: i32) -> Result<String, OwError> {
        let mut cmd = String::from("w\\p\\l");
        encoding::push_str(&mut cmd, verb);
        encoding::push_int(&mut cmd, cycle as i64);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let result = encoding::rest_str(&mut toks);
        Ok(result)
    }

    /// Emulate Tag. Emulate a credential to an external 125 kHz reader. Wire: `w\p\u`
    pub fn emulate(&mut self, verb: &str, name: &str) -> Result<String, OwError> {
        let mut cmd = String::from("w\\p\\u");
        encoding::push_str(&mut cmd, verb);
        encoding::push_str(&mut cmd, name);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let result = encoding::rest_str(&mut toks);
        Ok(result)
    }
}

/// Spontaneous event frames this menu emits:
/// (id, binary, payload "name=wiretype,...", description).
pub const EVENTS: &[(&str, bool, &str, &str)] = &[
    ("rfid", false, "data=string", "125 kHz tag stream: format, facility code and card number when the format has them, and id of each tag decoded while 's 1' is on or a search started by 'l on' is running"),
    ("rfid_wave", false, "data=string", "Wave scope output of 'e': one line per event - dump samples, wave-scope state, saved filename"),
];
