//! Modbus RTU menu - generated from fwMenuModbus. Do not edit.

use crate::encoding;
use crate::transport::{OwError, Transport};

pub struct Modbus<'a> {
    pub(crate) t: &'a mut Transport,
}

impl<'a> Modbus<'a> {
    /// Status. Prints one line of key=value Modbus engine status: state role addr baud fmt rxFrames rxCrcErr rxFrameErr txFrames slaveReq slaveRsp slaveExc mstReq mstOk mstTimeout mstExc mstBad echoBad echoMissing evDrop pinFix why bias term, then rxBytes rxOverrun slaveBcast mstBcast lateDrop mstQueued t15Us t35Us mstTurnUs mstTurnMaxUs slvTurnUs slvTurnMaxUs events. state is off, wait (enabled, the board cannot carry the bus yet; why= says what is missing) or run. Wire-parseable, append-only. Wire: `i\x\s`
    pub fn show_status(&mut self) -> Result<String, OwError> {
        let cmd = String::from("i\\x\\s");
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let status = encoding::rest_str(&mut toks);
        Ok(status)
    }

    /// Read. Master: reads coils (FC01), discrete inputs (FC02), holding registers (FC03) or input registers (FC04) from a slave and waits for the reply. Prints the result, the exception code (00 unless result is exception), the turnaround in microseconds, the value count and the values (0/1 for bits, decimal for registers). Wire: `i\x\r`
    pub fn read_values(&mut self, unit: i32, table: &str, addr: i32, count: i32) -> Result<(String, u8, i32, i32, String), OwError> {
        let mut cmd = String::from("i\\x\\r");
        encoding::push_int(&mut cmd, unit as i64);
        encoding::push_str(&mut cmd, table);
        encoding::push_int(&mut cmd, addr as i64);
        encoding::push_int(&mut cmd, count as i64);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let result = encoding::rest_str(&mut toks);
        let exception = encoding::tok_hex(&mut toks)? as u8;
        let turn_us = encoding::tok_int(&mut toks)? as i32;
        let count = encoding::tok_int(&mut toks)? as i32;
        let values = encoding::rest_str(&mut toks);
        Ok((result, exception, turn_us, count, values))
    }

    /// Write. Master: writes coils or holding registers and waits for the reply: one value uses FC05 / FC06, several FC0F / FC10. Values are 0/1 for coils, 0..65535 (or 0x hex, or -32768..-1) for registers. Unit 0 broadcasts: every slave applies it and none answers (result broadcast). Wire: `i\x\w`
    pub fn write_values(&mut self, unit: i32, table: &str, addr: i32, values: &str) -> Result<(String, u8, i32), OwError> {
        let mut cmd = String::from("i\\x\\w");
        encoding::push_int(&mut cmd, unit as i64);
        encoding::push_str(&mut cmd, table);
        encoding::push_int(&mut cmd, addr as i64);
        encoding::push_str(&mut cmd, values);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let result = encoding::rest_str(&mut toks);
        let exception = encoding::tok_hex(&mut toks)? as u8;
        let turn_us = encoding::tok_int(&mut toks)? as i32;
        Ok((result, exception, turn_us))
    }

    /// Raw. Master: sends any function code with any data (CRC added) and prints the reply PDU (function code + data, no unit or CRC). Only the unit, the function code and an exception are checked -- for functions this firmware does not build, and for illegal requests on purpose. Wire: `i\x\x`
    pub fn raw_request(&mut self, unit: i32, fc: u8, data: &[u8]) -> Result<(String, u8, i32, Vec<u8>), OwError> {
        let mut cmd = String::from("i\\x\\x");
        encoding::push_int(&mut cmd, unit as i64);
        encoding::push_hex(&mut cmd, fc as u64, 2);
        encoding::push_bytes(&mut cmd, data);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let result = encoding::rest_str(&mut toks);
        let exception = encoding::tok_hex(&mut toks)? as u8;
        let turn_us = encoding::tok_int(&mut toks)? as i32;
        let reply_bytes = encoding::rest_bytes(&mut toks)?;
        Ok((result, exception, turn_us, reply_bytes))
    }

    /// Send With Gap. Receiver test aid: sends a raw request with the line held idle for gapUs microseconds after one byte, and/or with its CRC corrupted. A gap over t1.5 (see t15Us in Status) must make every receiver drop the frame (rxFrameErr), over t3.5 split it in two (rxCrcErr); a bad CRC must be ignored (rxCrcErr) -- the slave stays silent and this command reports timeout. Wire: `i\x\g`
    pub fn send_with_gap(&mut self, gap_us: i32, after_byte: i32, bad_crc: bool, unit: i32, fc: u8, data: &[u8]) -> Result<(String, u8, i32, Vec<u8>), OwError> {
        let mut cmd = String::from("i\\x\\g");
        encoding::push_int(&mut cmd, gap_us as i64);
        encoding::push_int(&mut cmd, after_byte as i64);
        encoding::push_bool(&mut cmd, bad_crc);
        encoding::push_int(&mut cmd, unit as i64);
        encoding::push_hex(&mut cmd, fc as u64, 2);
        encoding::push_bytes(&mut cmd, data);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let result = encoding::rest_str(&mut toks);
        let exception = encoding::tok_hex(&mut toks)? as u8;
        let turn_us = encoding::tok_int(&mut toks)? as i32;
        let reply_bytes = encoding::rest_bytes(&mut toks)?;
        Ok((result, exception, turn_us, reply_bytes))
    }

    /// Events. Turns the Modbus console events on or off: [*modbus <ts> <seq> <src> <kind> <a> <b> <hex bytes...> <final>]. Mode 1 reports frames from other nodes (rx) and writes this slave applied (wr), mode 2 also this board's own frames (tx). Wire: `i\x\v`
    pub fn receive_events(&mut self, mode: i32) -> Result<(), OwError> {
        let mut cmd = String::from("i\\x\\v");
        encoding::push_int(&mut cmd, mode as i64);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Clear Counters. Zeros every Modbus counter and turnaround in Status (s). The engine, the queue and the slave table are unaffected. Wire: `i\x\c`
    pub fn clear_counters(&mut self) -> Result<(), OwError> {
        let cmd = String::from("i\\x\\c");
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Table Get. Reads this board's own slave table (what a master reads from it): coils 0..127, discrete inputs 0..63, holding registers 0..127, input registers 0..63. Prints the count and the values (0/1 for bits, decimal for registers). Wire: `i\x\t`
    pub fn table_get(&mut self, table: &str, addr: i32, count: i32) -> Result<(i32, String), OwError> {
        let mut cmd = String::from("i\\x\\t");
        encoding::push_str(&mut cmd, table);
        encoding::push_int(&mut cmd, addr as i64);
        encoding::push_int(&mut cmd, count as i64);
        let resp = self.t.call(&cmd)?;
        let mut toks = resp.split_whitespace();
        let count = encoding::tok_int(&mut toks)? as i32;
        let values = encoding::rest_str(&mut toks);
        Ok((count, values))
    }

    /// Table Put. Writes this board's own slave table, including the read-only tables a master cannot write (discrete inputs, input registers): values 0/1 for bits, 0..65535 (or 0x hex, or -32768..-1) for registers. Wire: `i\x\u`
    pub fn table_put(&mut self, table: &str, addr: i32, values: &str) -> Result<(), OwError> {
        let mut cmd = String::from("i\\x\\u");
        encoding::push_str(&mut cmd, table);
        encoding::push_int(&mut cmd, addr as i64);
        encoding::push_str(&mut cmd, values);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Enable. When on, the Modbus RTU engine takes UART1 and GPIO8..11 and runs the bus through the RS-485 transceiver in the chosen Role. Turning it on turns SAE J1708 (i\v) off, and turning J1708 on turns Modbus off: they share the port. The UART menu, UART from scripts and serial-LED strips on those pins wait until it is off again. A FreeWili 2 needs the Orca fitted and the header IO voltage at 3.3 V; until then the engine waits and retries. Wire: `i\x\e`
    pub fn enable(&mut self) -> Result<(), OwError> {
        let cmd = String::from("i\\x\\e");
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Role. master sends requests (Read, Write, Raw); slave answers requests for its Address from its table and applies broadcast writes; monitor only listens (never drives the bus) and reports every frame as events. Wire: `i\x\o`
    pub fn role(&mut self, value: i32) -> Result<(), OwError> {
        let mut cmd = String::from("i\\x\\o");
        encoding::push_int(&mut cmd, value as i64);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Address. This board's slave address (unit id) 1..247 in the slave role. Defaults: FreeWili 2 = 2, WILi Industrial badge = 3. Wire: `i\x\a`
    pub fn address(&mut self, value: i32) -> Result<(), OwError> {
        let mut cmd = String::from("i\\x\\a");
        encoding::push_int(&mut cmd, value as i64);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Baud. Bus speed in bits per second, 1200..115200 (default 19200, the Modbus default). Wire: `i\x\f`
    pub fn baud(&mut self, value: i32) -> Result<(), OwError> {
        let mut cmd = String::from("i\\x\\f");
        encoding::push_int(&mut cmd, value as i64);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Parity. Parity bit: none, even (default, the Modbus default) or odd. Wire: `i\x\p`
    pub fn parity(&mut self, value: i32) -> Result<(), OwError> {
        let mut cmd = String::from("i\\x\\p");
        encoding::push_int(&mut cmd, value as i64);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Stop Bits. Stop bits, 1 (default) or 2. Wire: `i\x\n`
    pub fn stop_bits(&mut self, value: i32) -> Result<(), OwError> {
        let mut cmd = String::from("i\\x\\n");
        encoding::push_int(&mut cmd, value as i64);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Response Timeout. Master: how long a slave has to START its reply after the request ended, 10..10000 ms (default 500). Wire: `i\x\m`
    pub fn response_timeout(&mut self, value: i32) -> Result<(), OwError> {
        let mut cmd = String::from("i\\x\\m");
        encoding::push_int(&mut cmd, value as i64);
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Termination. When on, the 120 ohm bus termination across A/B is switched in while Modbus runs (the badge's photorelay, the Orca's relay). Off by default. Wire: `i\x\l`
    pub fn termination(&mut self) -> Result<(), OwError> {
        let cmd = String::from("i\\x\\l");
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Bias 5V Pin 13. When on, DB15 pin 13 sources 5 V while Modbus runs: the supply for bus bias resistors (4.7 kOhm from pin 13 to pin 4 = A, 4.7 kOhm from pin 12 = B to pin 8 = GND). Off (the default), and whenever Modbus is off or waiting, pin 13 is high impedance and never driven low. Wire: `i\x\b`
    pub fn bias5v_pin13(&mut self) -> Result<(), OwError> {
        let cmd = String::from("i\\x\\b");
        self.t.call(&cmd)?;
        Ok(())
    }

    /// Modbus TCP. Modbus TCP server / gateway on port 502, bound on every network interface (USB network, T1S, T1L), up to 2 clients. Units 255, 0 and this board's Address are answered from its slave table; other units are forwarded to the RS-485 bus when Modbus runs as master. Off by default. Wire: `i\x\i`
    pub fn modbus_tcp(&mut self) -> Result<(), OwError> {
        let cmd = String::from("i\\x\\i");
        self.t.call(&cmd)?;
        Ok(())
    }
}

/// Spontaneous event frames this menu emits:
/// (id, binary, payload "name=wiretype,...", description).
pub const EVENTS: &[(&str, bool, &str, &str)] = &[
    ("modbus", false, "src=string,kind=string,start_us_or_addr=decU64,end_us_or_count=decU64,data_bytes=hexbytes", "A Modbus frame or slave write (Events v on). src rx = a frame from another node, tx = this board's own frame as its receiver heard it (mode 2), wr = a write this slave applied. rx/tx: kind req, rsp, exc or err, then the start and end time on the wire in microseconds since boot and the whole frame incl. CRC; the final 0/1 is 1 when the CRC is valid and the framing clean. wr: kind c (coils) or h (holding registers), then the start address and the count and the values now in the table; the final value is 1 when the write was addressed to this unit, 0 for a broadcast"),
];
