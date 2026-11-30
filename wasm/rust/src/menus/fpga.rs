//! FPGA menu - generated from fwMenuFPGA. Do not edit.
//! Each method packs its args into a Vec<u8> and calls the host
//! import `ow_call(cmd_index, args, args_len, ret, ret_cap)` via
//! crate::transport::call - the firmware assembles/decodes the
//! wire command natively; there is no encoding/framing here.

use crate::transport::OwError;

pub struct Fpga<'a> {
    #[allow(dead_code)]
    pub(crate) t: &'a mut (),
}

impl<'a> Fpga<'a> {
    /// Load Design. Load a custom FPGA design from a .fwfpga container: directions are set from the container header before programming, the design's ID block must match it, then the outputs are armed. Wire: `h\f\l`
    pub fn load_design(&mut self, path: &str) -> Result<(i32, i32, bool, i32), OwError> {
        let mut a = crate::transport::Args::new();
        a.str(path);
        let mut _r = crate::transport::call(696 /* CMD_HARDWARE_FPGA_LOAD_DESIGN */, &a)?;
        Ok((_r.i32(), _r.i32(), _r.u8() != 0, _r.i32()))
    }

    /// Restore Stock. Disarm any custom design and reload the gateware bundled in this firmware, then re-apply the stock IO-direction settings. Wire: `h\f\t`
    pub fn restore_stock(&mut self) -> Result<(), OwError> {
        let a = crate::transport::Args::new();
        let _r = crate::transport::call(700 /* CMD_HARDWARE_FPGA_RESTORE_STOCK */, &a)?;
        Ok(())
    }

    /// Status. Report which gateware is loaded (stock|file|nvcm|none), whether a custom design is armed, live CDONE, design id/version/capabilities, FPGA clock, the packed IO profile, design name, last load time and the last error token. Wire: `h\f\s`
    pub fn status(&mut self) -> Result<(String, bool, bool, i32, i32, u32, i32, u32, String, i32, String, String), OwError> {
        let a = crate::transport::Args::new();
        let mut _r = crate::transport::call(699 /* CMD_HARDWARE_FPGA_STATUS */, &a)?;
        Ok((_r.string(), _r.u8() != 0, _r.u8() != 0, _r.i32(), _r.i32(), _r.u32(), _r.i32(), _r.u32(), _r.string(), _r.i32(), _r.string(), _r.string()))
    }

    /// Read Register. Read count bytes from the FPGA register bus starting at addr, inside an IO_CONFIG_EN window. Wire: `h\f\r`
    pub fn read_register(&mut self, addr: u8, count: i32) -> Result<Vec<u8>, OwError> {
        let mut a = crate::transport::Args::new();
        a.u8(addr);
        a.i32(count);
        let mut _r = crate::transport::call(698 /* CMD_HARDWARE_FPGA_READ_REGISTER */, &a)?;
        Ok(_r.bytes())
    }

    /// Write Register. Write bytes to the FPGA register bus starting at addr, inside an IO_CONFIG_EN window. Wire: `h\f\w`
    pub fn write_register(&mut self, addr: u8, data: &[u8]) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.u8(addr);
        a.bytes(data);
        let _r = crate::transport::call(701 /* CMD_HARDWARE_FPGA_WRITE_REGISTER */, &a)?;
        Ok(())
    }

    /// Stream Read. Burst-read count bytes from the fw2_shell stream FIFO (register 0x61, hold-address) and return them as hex. Wire: `h\f\x`
    pub fn stream_read(&mut self, count: i32) -> Result<Vec<u8>, OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(count);
        let mut _r = crate::transport::call(702 /* CMD_HARDWARE_FPGA_STREAM_READ */, &a)?;
        Ok(_r.bytes())
    }

    /// Capture Stream To File. Pull count bytes from the armed design's stream FIFO in 256-byte hold-address bursts and write them to a file on the SD card; fetch it with the file-system send-to-PC command. Wire: `h\f\c`
    pub fn capture_to_file(&mut self, count: i32, path: &str) -> Result<(i32, i32), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(count);
        a.str(path);
        let mut _r = crate::transport::call(694 /* CMD_HARDWARE_FPGA_CAPTURE_TO_FILE */, &a)?;
        Ok((_r.i32(), _r.i32()))
    }

    /// PIO Link Capture. T2 parallel link: PIO1 samples GPIO8-15 on every rising edge of GPIO26 (the armed design drives both over the inner nets), DMA into PSRAM, then write the bytes to a file on the SD card. Wire: `h\f\p`
    pub fn pio_link_capture(&mut self, count: i32, path: &str) -> Result<(i32, i32), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(count);
        a.str(path);
        let mut _r = crate::transport::call(697 /* CMD_HARDWARE_FPGA_PIO_LINK_CAPTURE */, &a)?;
        Ok((_r.i32(), _r.i32()))
    }

    /// Link Stream. RP2350-clocked PIO link with lossless back-pressure: capture a continuous FPGA->RP2350 stream to a file, or send a counter pattern RP2350->FPGA, depending on the armed design's profile. Wire: `h\f\k`
    pub fn link_stream(&mut self, count: i32, path: &str, div: i32) -> Result<(i32, i32), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(count);
        a.str(path);
        a.i32(div);
        let mut _r = crate::transport::call(695 /* CMD_HARDWARE_FPGA_LINK_STREAM */, &a)?;
        Ok((_r.i32(), _r.i32()))
    }
}
