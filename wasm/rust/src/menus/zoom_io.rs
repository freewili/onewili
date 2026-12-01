//! ZoomIO Functions menu - generated from fwMenuZoomIO. Do not edit.
//! Each method packs its args into a Vec<u8> and calls the host
//! import `ow_call(cmd_index, args, args_len, ret, ret_cap)` via
//! crate::transport::call - the firmware assembles/decodes the
//! wire command natively; there is no encoding/framing here.

use crate::transport::OwError;

pub struct ZoomIo<'a> {
    #[allow(dead_code)]
    pub(crate) t: &'a mut (),
}

impl<'a> ZoomIo<'a> {
    /// Stream ZoomIO Data. Enables or disables the host text and binary streams of ZoomIO output messages.. Wire: `s\b\o`
    pub fn enable_rx_stream(&mut self, enable: i32) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(enable);
        let _r = crate::transport::call(359 /* CMD_SCRIPTING_ZOOM_IO_ENABLE_RX_STREAM */, &a)?;
        Ok(())
    }

    /// Write to FIFO. Writes one message to the ZoomIO input FIFO. With the schedule table running, it is sent in place of the next due entry, and its delay sets the gap before the table continues.. Wire: `s\b\w`
    pub fn send_data(&mut self, delay: i32, data: &[u8]) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(delay);
        a.bytes(data);
        let _r = crate::transport::call(360 /* CMD_SCRIPTING_ZOOM_IO_SEND_DATA */, &a)?;
        Ok(())
    }

    /// Update Schedule Table. Sets one schedule-table entry: its message and the delay in microseconds from sending it to sending the next entry.. Wire: `s\b\u`
    pub fn update_table_data(&mut self, table_index: i32, delay: i32, data: &[u8]) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(table_index);
        a.i32(delay);
        a.bytes(data);
        let _r = crate::transport::call(361 /* CMD_SCRIPTING_ZOOM_IO_UPDATE_TABLE_DATA */, &a)?;
        Ok(())
    }

    /// Setup Schedule Table. Sets the number of schedule-table entries (0 to disable). Entry 0 is sent at once and the table repeats forever.. Wire: `s\b\p`
    pub fn enable_schedule_table(&mut self, number_of_entries: i32) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(number_of_entries);
        let _r = crate::transport::call(362 /* CMD_SCRIPTING_ZOOM_IO_ENABLE_SCHEDULE_TABLE */, &a)?;
        Ok(())
    }

    /// Compile test. Compiles built-in ZoomIO milestone program and launches it on core1 as RISC-V. Wire: `s\b\c`
    pub fn compile_test(&mut self) -> Result<String, OwError> {
        let a = crate::transport::Args::new();
        let mut _r = crate::transport::call(363 /* CMD_SCRIPTING_ZOOM_IO_COMPILE_TEST */, &a)?;
        Ok(_r.string())
    }

    /// Load ZoomIO. Compile and load a ZoomIO program without starting it, so its input FIFO can be written before Run. Wire: `s\b\l`
    pub fn load(&mut self, path: &str) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.str(path);
        let _r = crate::transport::call(691 /* CMD_SCRIPTING_ZOOM_IO_LOAD */, &a)?;
        Ok(())
    }

    /// Run ZoomIO. Compile and run a ZoomIO program on the RISC-V core1; an empty path runs the loaded program. Wire: `s\b\r`
    pub fn run_zio(&mut self, path: &str) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.str(path);
        let _r = crate::transport::call(364 /* CMD_SCRIPTING_ZOOM_IO_RUN_ZIO */, &a)?;
        Ok(())
    }

    /// Stop ZoomIO. Reset core1 to stop the running program. Wire: `s\b\s`
    pub fn stop_zio(&mut self) -> Result<(), OwError> {
        let a = crate::transport::Args::new();
        let _r = crate::transport::call(365 /* CMD_SCRIPTING_ZOOM_IO_STOP_ZIO */, &a)?;
        Ok(())
    }

    /// Enable ZoomIO Message Queue. Turns on or off the queue that keeps ZoomIO output messages for scripts on the device, which read them with m. It keeps the 15 newest messages in one 32 KiB PSRAM block.. Wire: `s\b\e`
    pub fn enable_message_queue(&mut self, enable: i32) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(enable);
        let _r = crate::transport::call(692 /* CMD_SCRIPTING_ZOOM_IO_ENABLE_MESSAGE_QUEUE */, &a)?;
        Ok(())
    }

    /// Read ZoomIO Message. Returns the next chunk (up to 256 bytes) of the oldest message in the ZoomIO message queue (e): status, start time and duration in nanoseconds, the whole message length, the chunk's offset, whether more of the message follows, then the bytes in hex.. Wire: `s\b\m`
    pub fn read_message(&mut self) -> Result<(i32, i64, u64, i32, i32, bool, Vec<u8>), OwError> {
        let a = crate::transport::Args::new();
        let mut _r = crate::transport::call(693 /* CMD_SCRIPTING_ZOOM_IO_READ_MESSAGE */, &a)?;
        Ok((_r.i32(), _r.i64(), _r.u64(), _r.i32(), _r.i32(), _r.u8() != 0, _r.bytes()))
    }

    /// Probe Exec Window. Stages a known pattern in ZoomIO's SCRATCH_X exec window, runs the full core1 launch sequence, and reads it back. Wire: `s\b\x`
    pub fn exec_probe(&mut self) -> Result<(), OwError> {
        let a = crate::transport::Args::new();
        let _r = crate::transport::call(561 /* CMD_SCRIPTING_ZOOM_IO_EXEC_PROBE */, &a)?;
        Ok(())
    }
}
