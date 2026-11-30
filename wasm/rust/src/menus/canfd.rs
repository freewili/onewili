//! CANFD Functions menu - generated from fwMenuCANFD. Do not edit.
//! Each method packs its args into a Vec<u8> and calls the host
//! import `ow_call(cmd_index, args, args_len, ret, ret_cap)` via
//! crate::transport::call - the firmware assembles/decodes the
//! wire command natively; there is no encoding/framing here.

use crate::transport::OwError;

pub struct Canfd<'a> {
    #[allow(dead_code)]
    pub(crate) t: &'a mut (),
}

impl<'a> Canfd<'a> {
    /// ISO-TP Transport sub-menu.
    pub fn isotp(self) -> super::isotp::Isotp<'a> {
        super::isotp::Isotp { t: self.t }
    }

    /// Stream CAN(FD). Streams received CAN frames and errors to the host.. Wire: `i\c\o`
    pub fn enable_canfd_stream(&mut self, channel: i32, enabled: i32) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(channel);
        a.i32(enabled);
        let _r = crate::transport::call(58 /* CMD_IO_CANFD_ENABLE_CANFD_STREAM */, &a)?;
        Ok(())
    }

    /// Transmit CAN(FD). Transmits a CAN(FD) frame.. Wire: `i\c\w`
    pub fn write_canfd(&mut self, channel: i32, arb_id: u32, can_fd: i32, xtd_id: i32, data_in: &[u8]) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(channel);
        a.u32(arb_id);
        a.i32(can_fd);
        a.i32(xtd_id);
        a.bytes(data_in);
        let _r = crate::transport::call(59 /* CMD_IO_CANFD_WRITE_CANFD */, &a)?;
        Ok(())
    }

    /// Transmit CAN(FD) Periodic. Transmits a CAN(FD) frame periodically (period in us; 0 = as fast as possible).. Wire: `i\c\p`
    pub fn write_canfd_periodic(&mut self, index: i32, enable: i32, period: i32, channel: i32, arb_id: u32, can_fd: i32, xtd_id: i32, data_in: &[u8]) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(index);
        a.i32(enable);
        a.i32(period);
        a.i32(channel);
        a.u32(arb_id);
        a.i32(can_fd);
        a.i32(xtd_id);
        a.bytes(data_in);
        let _r = crate::transport::call(60 /* CMD_IO_CANFD_WRITE_CANFD_PERIODIC */, &a)?;
        Ok(())
    }

    /// Setup Filter. Sets up a hardware receive filter (the byte-filter args are optional).. Wire: `i\c\f`
    pub fn setup_filter(&mut self, channel: i32, index: i32, enable: i32, xtd_id: i32, mask: u32, accept: u32, maskb0: u32, accept_b0: u32, maskb1: u32, accept_b1: u32) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(channel);
        a.i32(index);
        a.i32(enable);
        a.i32(xtd_id);
        a.u32(mask);
        a.u32(accept);
        a.u32(maskb0);
        a.u32(accept_b0);
        a.u32(maskb1);
        a.u32(accept_b1);
        let _r = crate::transport::call(61 /* CMD_IO_CANFD_SETUP_FILTER */, &a)?;
        Ok(())
    }

    /// Read CAN Register(s). Reads 32-bit words from CAN controller SFR registers.. Wire: `i\c\r`
    pub fn read_can_registers(&mut self, channel: i32, start_address: u32, word_count: i32) -> Result<String, OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(channel);
        a.u32(start_address);
        a.i32(word_count);
        let mut _r = crate::transport::call(62 /* CMD_IO_CANFD_READ_CAN_REGISTERS */, &a)?;
        Ok(_r.string())
    }

    /// Set CAN Register. Sets a CAN controller register.. Wire: `i\c\s`
    pub fn set_can_register(&mut self, channel: i32, start_address: u32, byte_count: i32, word_to_write: u32) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(channel);
        a.u32(start_address);
        a.i32(byte_count);
        a.u32(word_to_write);
        let _r = crate::transport::call(63 /* CMD_IO_CANFD_SET_CAN_REGISTER */, &a)?;
        Ok(())
    }

    /// Enable CAN(FD) Receive Queue. Enables or disables the on-device receive queue that receive_canfd (v) reads from.. Wire: `i\c\e`
    pub fn enable_canfd_receive_queue(&mut self, channel: i32, enabled: i32) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(channel);
        a.i32(enabled);
        let _r = crate::transport::call(599 /* CMD_IO_CANFD_ENABLE_CANFD_RECEIVE_QUEUE */, &a)?;
        Ok(())
    }

    /// Receive CAN(FD). Pops the oldest received CAN(FD) frame from the on-device receive queue (frame=0 when empty).. Wire: `i\c\v`
    pub fn receive_canfd(&mut self, channel: i32) -> Result<(bool, i32, i32, u32, i32, i32, i32, i32, Vec<u8>), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(channel);
        let mut _r = crate::transport::call(600 /* CMD_IO_CANFD_RECEIVE_CANFD */, &a)?;
        Ok((_r.u8() != 0, _r.i32(), _r.i32(), _r.u32(), _r.i32(), _r.i32(), _r.i32(), _r.i32(), _r.bytes()))
    }

    /// Stream CAN(FD) List. Streams the per-filter latest-value list: one canList event per hardware-filter slot whose message changed, rate-limited, instead of every frame.. Wire: `i\c\l`
    pub fn stream_canfd_list(&mut self, channel: i32, mode: i32, rate_ms: i32) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(channel);
        a.i32(mode);
        a.i32(rate_ms);
        let _r = crate::transport::call(703 /* CMD_IO_CANFD_STREAM_CANFD_LIST */, &a)?;
        Ok(())
    }

    /// Request CAN(FD) List. Pushes the whole CAN(FD) list (every enabled filter slot) to the host again and returns how many canList events will follow.. Wire: `i\c\a`
    pub fn request_canfd_list(&mut self, channel: i32) -> Result<i32, OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(channel);
        let mut _r = crate::transport::call(704 /* CMD_IO_CANFD_REQUEST_CANFD_LIST */, &a)?;
        Ok(_r.i32())
    }

    /// Read CAN(FD) List Entry. Returns one slot of the CAN(FD) list: frames accepted by that hardware filter and the latest message it accepted (arms tracking on first use).. Wire: `i\c\g`
    pub fn read_canfd_list_entry(&mut self, channel: i32, index: i32) -> Result<(i32, u32, i32, i32, i32, Vec<u8>), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(channel);
        a.i32(index);
        let mut _r = crate::transport::call(705 /* CMD_IO_CANFD_READ_CANFD_LIST_ENTRY */, &a)?;
        Ok((_r.i32(), _r.u32(), _r.i32(), _r.i32(), _r.i32(), _r.bytes()))
    }
}
