//! FPGA menu - generated from fwMenuFPGA. Do not edit.

use crate::encoding;
use crate::transport::{OwError, Transport};

pub struct Fpga<'a> {
    pub(crate) t: &'a mut Transport,
}

impl<'a> Fpga<'a> {
    /// Load Design. Load a custom FPGA design from a .fwfpga container: directions are set from the container header before programming, the design's ID block must match it, then the outputs are armed. Wire: `h\f\l`
    pub fn load_design(&mut self, path: &str) -> Result<(i32, i32, bool, i32), OwError> {
        let mut cmd = String::from("h\\f\\l");
        encoding::push_str(&mut cmd, path);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let id = encoding::tok_int(&mut toks)? as i32;
        let version = encoding::tok_int(&mut toks)? as i32;
        let cdone = encoding::tok_bool(&mut toks)?;
        let loadms = encoding::tok_int(&mut toks)? as i32;
        Ok((id, version, cdone, loadms))
    }

    /// Restore Stock. Disarm any custom design and reload the gateware bundled in this firmware, then re-apply the stock IO-direction settings. Wire: `h\f\t`
    pub fn restore_stock(&mut self) -> Result<(), OwError> {
        let cmd = String::from("h\\f\\t");
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Status. Report which gateware is loaded (stock|file|nvcm|none), whether a custom design is armed, live CDONE, design id/version/capabilities, FPGA clock, the packed IO profile, design name, last load time and the last error token. Wire: `h\f\s`
    pub fn status(&mut self) -> Result<(String, bool, bool, i32, i32, u32, i32, u32, String, i32, String, String), OwError> {
        let cmd = String::from("h\\f\\s");
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let source = encoding::rest_str(&mut toks);
        let armed = encoding::tok_bool(&mut toks)?;
        let cdone = encoding::tok_bool(&mut toks)?;
        let id = encoding::tok_int(&mut toks)? as i32;
        let version = encoding::tok_int(&mut toks)? as i32;
        let caps = encoding::tok_hex(&mut toks)? as u32;
        let clockhz = encoding::tok_int(&mut toks)? as i32;
        let profile = encoding::tok_hex(&mut toks)? as u32;
        let name = encoding::rest_str(&mut toks);
        let loadms = encoding::tok_int(&mut toks)? as i32;
        let error = encoding::rest_str(&mut toks);
        let contention = encoding::rest_str(&mut toks);
        Ok((source, armed, cdone, id, version, caps, clockhz, profile, name, loadms, error, contention))
    }

    /// Read Register. Read count bytes from the FPGA register bus starting at addr, inside an IO_CONFIG_EN window. Wire: `h\f\r`
    pub fn read_register(&mut self, addr: u8, count: i32) -> Result<Vec<u8>, OwError> {
        let mut cmd = String::from("h\\f\\r");
        encoding::push_hex(&mut cmd, addr as u64, 2);
        encoding::push_int(&mut cmd, count as i64);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let data = encoding::rest_bytes(&mut toks)?;
        Ok(data)
    }

    /// Write Register. Write bytes to the FPGA register bus starting at addr, inside an IO_CONFIG_EN window. Wire: `h\f\w`
    pub fn write_register(&mut self, addr: u8, data: &[u8]) -> Result<(), OwError> {
        let mut cmd = String::from("h\\f\\w");
        encoding::push_hex(&mut cmd, addr as u64, 2);
        encoding::push_bytes(&mut cmd, data);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Stream Read. Burst-read count bytes from the fw2_shell stream FIFO (register 0x61, hold-address) and return them as hex. Wire: `h\f\x`
    pub fn stream_read(&mut self, count: i32) -> Result<Vec<u8>, OwError> {
        let mut cmd = String::from("h\\f\\x");
        encoding::push_int(&mut cmd, count as i64);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let data = encoding::rest_bytes(&mut toks)?;
        Ok(data)
    }

    /// Capture Stream To File. Pull count bytes from the armed design's stream FIFO in 256-byte hold-address bursts and write them to a file on the SD card; fetch it with the file-system send-to-PC command. Wire: `h\f\c`
    pub fn capture_to_file(&mut self, count: i32, path: &str) -> Result<(i32, i32), OwError> {
        let mut cmd = String::from("h\\f\\c");
        encoding::push_int(&mut cmd, count as i64);
        encoding::push_str(&mut cmd, path);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let bytes = encoding::tok_int(&mut toks)? as i32;
        let ms = encoding::tok_int(&mut toks)? as i32;
        Ok((bytes, ms))
    }

    /// PIO Link Capture. T2 parallel link: PIO1 samples GPIO8-15 on every rising edge of GPIO26 (the armed design drives both over the inner nets), DMA into PSRAM, then write the bytes to a file on the SD card. Wire: `h\f\p`
    pub fn pio_link_capture(&mut self, count: i32, path: &str) -> Result<(i32, i32), OwError> {
        let mut cmd = String::from("h\\f\\p");
        encoding::push_int(&mut cmd, count as i64);
        encoding::push_str(&mut cmd, path);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let bytes = encoding::tok_int(&mut toks)? as i32;
        let ms = encoding::tok_int(&mut toks)? as i32;
        Ok((bytes, ms))
    }

    /// Link Stream. RP2350-clocked PIO link with lossless back-pressure: capture a continuous FPGA->RP2350 stream to a file, or send a counter pattern RP2350->FPGA, depending on the armed design's profile. Wire: `h\f\k`
    pub fn link_stream(&mut self, count: i32, path: &str, div: i32) -> Result<(i32, i32), OwError> {
        let mut cmd = String::from("h\\f\\k");
        encoding::push_int(&mut cmd, count as i64);
        encoding::push_str(&mut cmd, path);
        encoding::push_int(&mut cmd, div as i64);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let bytes = encoding::tok_int(&mut toks)? as i32;
        let ms = encoding::tok_int(&mut toks)? as i32;
        Ok((bytes, ms))
    }
}
