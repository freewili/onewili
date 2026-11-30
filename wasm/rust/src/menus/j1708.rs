//! SAE J1708 menu - generated from fwMenuJ1708. Do not edit.
//! Each method packs its args into a Vec<u8> and calls the host
//! import `ow_call(cmd_index, args, args_len, ret, ret_cap)` via
//! crate::transport::call - the firmware assembles/decodes the
//! wire command natively; there is no encoding/framing here.

use crate::transport::OwError;

pub struct J1708<'a> {
    #[allow(dead_code)]
    pub(crate) t: &'a mut (),
}

impl<'a> J1708<'a> {
    /// Status. Prints one line of key=value J1708 engine status: state rxMsg rxErrCsum rxErrFrame rxBytes txMsg txCollision txRetryFail txAborted busIdleUs, then rxEcho rxOverflow txQueued txLate perSent perSkip pinFix why, then bias. state is off, wait (enabled, the board cannot carry J1708 yet; why= says what is missing) or run. bias is DB15 pin 13 (Bias 5V Pin 13, b): on, off, wait:<reason> or off:<reason>. Wire-parseable, append-only. Wire: `i\v\s`
    pub fn show_status(&mut self) -> Result<String, OwError> {
        let a = crate::transport::Args::new();
        let mut _r = crate::transport::call(657 /* CMD_IO_J1708_SHOW_STATUS */, &a)?;
        Ok(_r.string())
    }

    /// Send Message. Sends one J1708 message and waits (up to 2 s) until it is on the wire: waits for 10 + 2 x priority bit times of bus idle, transmits while reading every bit back, and retries after a lost arbitration (8 tries). Prints the result (sent, lost, fault, timeout, off, full), the attempts used and the checksum it appended. Wire: `i\v\w`
    pub fn send_message(&mut self, priority: i32, mid: u8, data_bytes: &[u8]) -> Result<(String, i32, u8), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(priority);
        a.u8(mid);
        a.bytes(data_bytes);
        let mut _r = crate::transport::call(658 /* CMD_IO_J1708_SEND_MESSAGE */, &a)?;
        Ok((_r.string(), _r.i32(), _r.u8()))
    }

    /// Queue Message. Queues one J1708 message and returns at once (queued, full or off, plus its sequence number); the engine sends it when the bus allows, exactly like Send. Up to 8 messages wait in the queue, sent in order. Wire: `i\v\k`
    pub fn queue_message(&mut self, priority: i32, mid: u8, data_bytes: &[u8]) -> Result<(String, i32), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(priority);
        a.u8(mid);
        a.bytes(data_bytes);
        let mut _r = crate::transport::call(659 /* CMD_IO_J1708_QUEUE_MESSAGE */, &a)?;
        Ok((_r.string(), _r.i32()))
    }

    /// Send With Gap. Receiver test aid: queues a message with an idle gap of the given number of bit times after one byte. J1708 allows at most 2 bit times between the bytes of a message: a 3..9 bit gap must be counted as a framing error (rxErrFrame) by every receiver, and 10 or more splits it into two messages. Wire: `i\v\g`
    pub fn send_with_gap(&mut self, gap_bits: i32, after_byte: i32, priority: i32, mid: u8, data_bytes: &[u8]) -> Result<(String, i32), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(gap_bits);
        a.i32(after_byte);
        a.i32(priority);
        a.u8(mid);
        a.bytes(data_bytes);
        let mut _r = crate::transport::call(660 /* CMD_IO_J1708_SEND_WITH_GAP */, &a)?;
        Ok((_r.string(), _r.i32()))
    }

    /// Receive Events. Turns the received-message console events on or off: [*j1708 <ts> <seq> <arrival_us> <mid> <hex bytes...> <csumOk>]. Mode 1 reports messages from other nodes, mode 2 also this board's own as its receiver heard them. Wire: `i\v\r`
    pub fn receive_events(&mut self, mode: i32) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(mode);
        let _r = crate::transport::call(661 /* CMD_IO_J1708_RECEIVE_EVENTS */, &a)?;
        Ok(())
    }

    /// Clear Counters. Zeros every J1708 counter in Status (s). The engine, the queue and the periodic slots are unaffected. Wire: `i\v\c`
    pub fn clear_counters(&mut self) -> Result<(), OwError> {
        let a = crate::transport::Args::new();
        let _r = crate::transport::call(662 /* CMD_IO_J1708_CLEAR_COUNTERS */, &a)?;
        Ok(())
    }

    /// Periodic Set. Sets one of 8 periodic transmit slots and enables it: the message (checksum added) is queued every period. The slots are not saved and are off at boot. Wire: `i\v\p`
    pub fn periodic_set(&mut self, slot: i32, period_ms: i32, priority: i32, mid: u8, data_bytes: &[u8]) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(slot);
        a.i32(period_ms);
        a.i32(priority);
        a.u8(mid);
        a.bytes(data_bytes);
        let _r = crate::transport::call(663 /* CMD_IO_J1708_PERIODIC_SET */, &a)?;
        Ok(())
    }

    /// Periodic Enable. Turns a periodic slot (or, with slot 0, every slot that has been set) on or off without changing its message. Wire: `i\v\o`
    pub fn periodic_enable(&mut self, slot: i32, enable: bool) -> Result<(), OwError> {
        let mut a = crate::transport::Args::new();
        a.i32(slot);
        a.u8(if enable { 1 } else { 0 });
        let _r = crate::transport::call(664 /* CMD_IO_J1708_PERIODIC_ENABLE */, &a)?;
        Ok(())
    }

    /// Periodic List. Lists the periodic slots that have been set, one token each: slot:on|off:periodMs:priority:hex bytes (MID, data, checksum):sent, or none. Wire: `i\v\l`
    pub fn periodic_list(&mut self) -> Result<String, OwError> {
        let a = crate::transport::Args::new();
        let mut _r = crate::transport::call(665 /* CMD_IO_J1708_PERIODIC_LIST */, &a)?;
        Ok(_r.string())
    }

    /// Enable. When on, the J1708 engine takes UART1 and GPIO8..11 and runs the bus through the RS-485 transceiver (termination off, bias from the bus): 9600 baud, dominant-only drive, bit-level arbitration. The UART menu, UART from scripts and serial-LED strips on those pins wait until it is off again. A FreeWili 2 needs the Orca fitted and the header IO voltage at 3.3 V; until then the engine waits and retries. Wire: `i\v\e`
    pub fn enable(&mut self) -> Result<(), OwError> {
        let a = crate::transport::Args::new();
        let _r = crate::transport::call(666 /* CMD_IO_J1708_ENABLE */, &a)?;
        Ok(())
    }

    /// Bias 5V Pin 13. When on, DB15 pin 13 sources 5 V while J1708 runs: the supply for the bus bias resistors (4.7 kOhm from pin 13 to pin 4 = A, 4.7 kOhm from pin 12 = B to pin 8 = GND). Off (the default), and whenever J1708 is off or waiting, pin 13 is high impedance; it is never driven low, so several boards' pin 13 can share one wire and only the board(s) with this on supply it. Status (s) reports bias=on, off or wait:<reason>. Wire: `i\v\b`
    pub fn bias5v_pin13(&mut self) -> Result<(), OwError> {
        let a = crate::transport::Args::new();
        let _r = crate::transport::call(667 /* CMD_IO_J1708_BIAS5V_PIN13 */, &a)?;
        Ok(())
    }
}
