//! ZoomIO Functions menu - generated from fwMenuZoomIO. Do not edit.

use crate::encoding;
use crate::transport::{OwError, Transport};

pub struct ZoomIo<'a> {
    pub(crate) t: &'a mut Transport,
}

impl<'a> ZoomIo<'a> {
    /// Stream ZoomIO Data. Enables or disables the host text and binary streams of ZoomIO output messages.. Wire: `s\b\o`
    pub fn enable_rx_stream(&mut self, enable: i32) -> Result<(), OwError> {
        let mut cmd = String::from("s\\b\\o");
        encoding::push_int(&mut cmd, enable as i64);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Write to FIFO. Writes one message to the ZoomIO input FIFO. With the schedule table running, it is sent in place of the next due entry, and its delay sets the gap before the table continues.. Wire: `s\b\w`
    pub fn send_data(&mut self, delay: i32, data: &[u8]) -> Result<(), OwError> {
        let mut cmd = String::from("s\\b\\w");
        encoding::push_int(&mut cmd, delay as i64);
        encoding::push_bytes(&mut cmd, data);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Update Schedule Table. Sets one schedule-table entry: its message and the delay in microseconds from sending it to sending the next entry.. Wire: `s\b\u`
    pub fn update_table_data(&mut self, table_index: i32, delay: i32, data: &[u8]) -> Result<(), OwError> {
        let mut cmd = String::from("s\\b\\u");
        encoding::push_int(&mut cmd, table_index as i64);
        encoding::push_int(&mut cmd, delay as i64);
        encoding::push_bytes(&mut cmd, data);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Setup Schedule Table. Sets the number of schedule-table entries (0 to disable). Entry 0 is sent at once and the table repeats forever.. Wire: `s\b\p`
    pub fn enable_schedule_table(&mut self, number_of_entries: i32) -> Result<(), OwError> {
        let mut cmd = String::from("s\\b\\p");
        encoding::push_int(&mut cmd, number_of_entries as i64);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Compile test. Compiles built-in ZoomIO milestone program and launches it on core1 as RISC-V. Wire: `s\b\c`
    pub fn compile_test(&mut self) -> Result<String, OwError> {
        let cmd = String::from("s\\b\\c");
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let result = encoding::rest_str(&mut toks);
        Ok(result)
    }

    /// Load ZoomIO. Compile and load a ZoomIO program without starting it, so its input FIFO can be written before Run. Wire: `s\b\l`
    pub fn load(&mut self, path: &str) -> Result<(), OwError> {
        let mut cmd = String::from("s\\b\\l");
        encoding::push_str(&mut cmd, path);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Run ZoomIO. Compile and run a ZoomIO program on the RISC-V core1; an empty path runs the loaded program. Wire: `s\b\r`
    pub fn run_zio(&mut self, path: &str) -> Result<(), OwError> {
        let mut cmd = String::from("s\\b\\r");
        encoding::push_str(&mut cmd, path);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Stop ZoomIO. Reset core1 to stop the running program. Wire: `s\b\s`
    pub fn stop_zio(&mut self) -> Result<(), OwError> {
        let cmd = String::from("s\\b\\s");
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Enable ZoomIO Message Queue. Turns on or off the queue that keeps ZoomIO output messages for scripts on the device, which read them with m. It keeps the 15 newest messages in one 32 KiB PSRAM block.. Wire: `s\b\e`
    pub fn enable_message_queue(&mut self, enable: i32) -> Result<(), OwError> {
        let mut cmd = String::from("s\\b\\e");
        encoding::push_int(&mut cmd, enable as i64);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Read ZoomIO Message. Returns the next chunk (up to 256 bytes) of the oldest message in the ZoomIO message queue (e): status, start time and duration in nanoseconds, the whole message length, the chunk's offset, whether more of the message follows, then the bytes in hex.. Wire: `s\b\m`
    pub fn read_message(&mut self) -> Result<(i32, i64, u64, i32, i32, bool, Vec<u8>), OwError> {
        let cmd = String::from("s\\b\\m");
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let status = encoding::tok_int(&mut toks)? as i32;
        let start_ns = encoding::tok_int(&mut toks)?;
        let duration_ns = encoding::tok_u64(&mut toks)?;
        let length = encoding::tok_int(&mut toks)? as i32;
        let offset = encoding::tok_int(&mut toks)? as i32;
        let more = encoding::tok_bool(&mut toks)?;
        let data = encoding::rest_bytes(&mut toks)?;
        Ok((status, start_ns, duration_ns, length, offset, more, data))
    }

    /// Probe Exec Window. Stages a known pattern in ZoomIO's SCRATCH_X exec window, runs the full core1 launch sequence, and reads it back. Wire: `s\b\x`
    pub fn exec_probe(&mut self) -> Result<(), OwError> {
        let cmd = String::from("s\\b\\x");
        self.t.call(&cmd)?;
        Ok(())
    }
}

/// Spontaneous event frames this menu emits:
/// (id, binary, payload "name=wiretype,...", description).
pub const EVENTS: &[(&str, bool, &str, &str)] = &[
    ("zoomio", false, "status=decU8,start_ns=decS64,duration_ns=decU64,length=decU16,offset=decU16,data_bytes=hexbytes", "One chunk of a ZoomIO output message (Stream ZoomIO Data o on): status (non-zero = earlier messages were lost: bit 0 Overflow, bit 1 Oversize), the start time and duration in nanoseconds on the event clock, the whole message length, this chunk's offset within it, then at most 64 data bytes in hex. A longer message is several events with rising offsets; length and offset let a client reassemble it. An empty message is one event with length 0 and no bytes"),
    ("zoomioReport", true, "time_stamp_ns=decU64,duration_ns=decU64,length=decU16,status=decU8,data_bytes=hexbytes", "ZoomIO output message report (binary API, Stream ZoomIO Data o on): start time and duration in nanoseconds on the event clock, the message length, status (non-zero = earlier messages were lost: bit 0 Overflow, bit 1 Oversize), then the whole message's data bytes zero-padded to a multiple of 4. One frame per message; a frame that does not fit the binary queue is skipped"),
];
