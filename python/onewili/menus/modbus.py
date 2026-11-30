"""Modbus RTU menu - generated from fwMenuModbus. Do not edit."""
from __future__ import annotations

from result import Result

from .. import encoding
from ..menubase import MenuBase
from ..transport import Transport


class Modbus(MenuBase):
    r"""Modbus RTU (``i\x``)."""

    #: Spontaneous event frames this menu emits (match Transport.events
    #: frames by id). payload lists (name, wire_type) pairs.
    EVENTS = {
        "modbus": {"binary": False, "payload": [("src", "string"), ("kind", "string"), ("start_us_or_addr", "decU64"), ("end_us_or_count", "decU64"), ("data_bytes", "hexbytes")], "description": "A Modbus frame or slave write (Events v on). src rx = a frame from another node, tx = this board's own frame as its receiver heard it (mode 2), wr = a write this slave applied. rx/tx: kind req, rsp, exc or err, then the start and end time on the wire in microseconds since boot and the whole frame incl. CRC; the final 0/1 is 1 when the CRC is valid and the framing clean. wr: kind c (coils) or h (holding registers), then the start address and the count and the values now in the table; the final value is 1 when the write was addressed to this unit, 0 for a broadcast"},
    }

    def show_status(self) -> Result:
        r"""Status.

        Wire: ``i\x\s``

        Prints one line of key=value Modbus engine status: state role addr baud fmt rxFrames rxCrcErr rxFrameErr txFrames slaveReq slaveRsp slaveExc mstReq mstOk mstTimeout mstExc mstBad echoBad echoMissing evDrop pinFix why bias term, then rxBytes rxOverrun slaveBcast mstBcast lateDrop mstQueued t15Us t35Us mstTurnUs mstTurnMaxUs slvTurnUs slvTurnMaxUs events. state is off, wait (enabled, the board cannot carry the bus yet; why= says what is missing) or run. Wire-parseable, append-only

        Prints the Modbus engine status as one line of key=value pairs.
rxFrames counts valid frames from other nodes, rxCrcErr frames with a bad CRC, rxFrameErr broken ones (a gap over 1.5 characters inside, a UART parity or framing error, under 4 or over 256 bytes). txFrames counts frames this board sent.
slaveReq / slaveBcast count requests for this unit / broadcasts; slaveRsp normal replies, slaveExc exception replies.
mstReq counts requests sent as master; mstOk valid replies, mstExc exception replies, mstTimeout no reply, mstBad replies that failed the checks, mstBcast broadcasts; lateDrop valid frames nobody was waiting for.
echoBad / echoMissing count own frames that came back different / incomplete through this board's receiver (a wiring or direction fault).
mstTurnUs and slvTurnUs are the last request-end to reply-start times on the wire, as master and as slave (the Max values the largest since Clear); expect t35Us plus well under a millisecond.
bias and term are DB15 pin 13 and the termination: on, off, wait:<reason> or off:<reason>.

        Returns:
            Result: Ok(status: str) or Err(message).
        """
        return self._call("s", [], ["str"])

    def read_values(self, unit: int, table: str, addr: int, count: int) -> Result:
        r"""Read.

        Wire: ``i\x\r``

        Master: reads coils (FC01), discrete inputs (FC02), holding registers (FC03) or input registers (FC04) from a slave and waits for the reply. Prints the result, the exception code (00 unless result is exception), the turnaround in microseconds, the value count and the values (0/1 for bits, decimal for registers)

        Needs Enable (e) on and Role (o) master.
A request waits for 3.5 characters of bus silence, then goes out; the slave must start answering within Response Timeout (m).
result is ok, exception (the code says why: 01 illegal function, 02 illegal address, 03 illegal value), timeout (no reply), crc / frame / too_short / byte_count / unit_mismatch (a reply that failed the checks), or off / role / full / invalid when the request was refused.
Addresses are 0-based protocol addresses. Count: 1..2000 bits or 1..125 registers.

        Unit (1..247), table (c coils, d discretes, h holding, i input), start address, count

        Args:
            unit: unit (decU8).
            table: table (string).
            addr: addr (decU16).
            count: count (decU16).

        Returns:
            Result: Ok(result: str, exception: int, turn_us: int, count: int, values: str) or Err(message).
        """
        return self._call("r", [encoding.enc_int(unit), encoding.enc_str(table), encoding.enc_int(addr), encoding.enc_int(count)], ["str", "hex", "int", "int", "str"])

    def write_values(self, unit: int, table: str, addr: int, values: str) -> Result:
        r"""Write.

        Wire: ``i\x\w``

        Master: writes coils or holding registers and waits for the reply: one value uses FC05 / FC06, several FC0F / FC10. Values are 0/1 for coils, 0..65535 (or 0x hex, or -32768..-1) for registers. Unit 0 broadcasts: every slave applies it and none answers (result broadcast)

        Needs Enable (e) on and Role (o) master.
One value: Write Single Coil (05) or Write Single Register (06); two or more: Write Multiple Coils (0F, up to 1968) or Write Multiple Registers (10, up to 123).
The slave echoes the address and quantity (and for 05/06 the value); a different echo is reported as echo_mismatch.
After a broadcast the line stays quiet for 100 ms (the turnaround delay) before the next request.

        Unit (0 = broadcast, 1..247), table (c coils, h holding), start address, values

        Args:
            unit: unit (decU8).
            table: table (string).
            addr: addr (decU16).
            values: values (string).

        Returns:
            Result: Ok(result: str, exception: int, turn_us: int) or Err(message).
        """
        return self._call("w", [encoding.enc_int(unit), encoding.enc_str(table), encoding.enc_int(addr), encoding.enc_str(values)], ["str", "hex", "int"])

    def raw_request(self, unit: int, fc: int, data: bytes | bytearray) -> Result:
        r"""Raw.

        Wire: ``i\x\x``

        Master: sends any function code with any data (CRC added) and prints the reply PDU (function code + data, no unit or CRC). Only the unit, the function code and an exception are checked -- for functions this firmware does not build, and for illegal requests on purpose

        Needs Enable (e) on and Role (o) master.
Example: 1 03 00 00 00 02 reads holding registers 0 and 1 of unit 1; 1 08 00 00 12 34 is a Diagnostics echo.
result is ok when a reply with the same unit and function code came back, exception with its code, timeout when nothing came.
replyBytes is the reply's function code and data as received.

        Unit (0..247), function code hex, data bytes hex (optional)

        Args:
            unit: unit (decU8).
            fc: fc (hex8).
            data: data (hexbytes).

        Returns:
            Result: Ok(result: str, exception: int, turn_us: int, reply_bytes: bytes | bytearray) or Err(message).
        """
        return self._call("x", [encoding.enc_int(unit), encoding.enc_hex(fc, 2), encoding.enc_bytes(data)], ["str", "hex", "int", "bytes"])

    def send_with_gap(self, gap_us: int, after_byte: int, bad_crc: bool, unit: int, fc: int, data: bytes | bytearray) -> Result:
        r"""Send With Gap.

        Wire: ``i\x\g``

        Receiver test aid: sends a raw request with the line held idle for gapUs microseconds after one byte, and/or with its CRC corrupted. A gap over t1.5 (see t15Us in Status) must make every receiver drop the frame (rxFrameErr), over t3.5 split it in two (rxCrcErr); a bad CRC must be ignored (rxCrcErr) -- the slave stays silent and this command reports timeout

        Builds the request like Raw (x) and queues it with a test fault.
gapUs: the line stays idle (driver still on) for this long after byte afterByte (0 = the unit address); 0 = no gap. Modbus allows at most 1.5 character times inside a frame: up to 19200 baud that is 1.5 x (11 / baud) s, above it 750 us; 3.5 characters (1750 us above 19200 baud) end the frame.
badCrc 1 inverts the low CRC byte.
Not something a real Modbus master ever sends.

        Gap us (0 none), after byte (0 = after the unit), bad CRC 0/1, unit, function code hex, data bytes hex

        Args:
            gap_us: gap_us (decU32).
            after_byte: after_byte (decU8).
            bad_crc: bad_crc (bool).
            unit: unit (decU8).
            fc: fc (hex8).
            data: data (hexbytes).

        Returns:
            Result: Ok(result: str, exception: int, turn_us: int, reply_bytes: bytes | bytearray) or Err(message).
        """
        return self._call("g", [encoding.enc_int(gap_us), encoding.enc_int(after_byte), encoding.enc_bool(bad_crc), encoding.enc_int(unit), encoding.enc_hex(fc, 2), encoding.enc_bytes(data)], ["str", "hex", "int", "bytes"])

    def receive_events(self, mode: int) -> Result:
        r"""Events.

        Wire: ``i\x\v``

        Turns the Modbus console events on or off: [*modbus <ts> <seq> <src> <kind> <a> <b> <hex bytes...> <final>]. Mode 1 reports frames from other nodes (rx) and writes this slave applied (wr), mode 2 also this board's own frames (tx)

        rx / tx events: kind is req, rsp, exc (request / response / exception, paired in the order they appear) or err (bad CRC or framing); then the frame's start and end time on the wire (microseconds since boot) and every byte incl. CRC; the final value is 1 for a valid frame.
wr events: kind c or h, the start address, the count and the values now in the table; final 1 = addressed to this unit, 0 = broadcast.
In the monitor role (o) this is the bus decoder. Up to 8 events go out per main-loop pass; frames that could not be kept count as evDrop in Status. Events are off at boot.

        Enter 0 off, 1 frames from other nodes + slave writes, 2 also this board's own frames

        Args:
            mode: mode (decU8).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("v", [encoding.enc_int(mode)], [])

    def clear_counters(self) -> Result:
        r"""Clear Counters.

        Wire: ``i\x\c``

        Zeros every Modbus counter and turnaround in Status (s). The engine, the queue and the slave table are unaffected

        Sets rxFrames, rxCrcErr, rxFrameErr, txFrames, the slave and master counters, echoBad, echoMissing, evDrop, pinFix and the turnaround times back to 0.
Requests already queued still go out; the table keeps its values.
Clear before a test run, then read Status (s) after it: every counter then belongs to that run.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("c", [], [])

    def table_get(self, table: str, addr: int, count: int) -> Result:
        r"""Table Get.

        Wire: ``i\x\t``

        Reads this board's own slave table (what a master reads from it): coils 0..127, discrete inputs 0..63, holding registers 0..127, input registers 0..63. Prints the count and the values (0/1 for bits, decimal for registers)

        The table answers requests in the slave role and the Modbus TCP server's local units (255, 0, Address); it keeps its values while Modbus is off, and starts all zero at boot.
A master's writes to this board land here: Table Get shows them.
On the badge with Knob Mirror (k) on, input registers 0..7 and discrete inputs 0..3 follow the knobs.

        Table (c coils, d discretes, h holding, i input), start address, count

        Args:
            table: table (string).
            addr: addr (decU16).
            count: count (decU16).

        Returns:
            Result: Ok(count: int, values: str) or Err(message).
        """
        return self._call("t", [encoding.enc_str(table), encoding.enc_int(addr), encoding.enc_int(count)], ["int", "str"])

    def table_put(self, table: str, addr: int, values: str) -> Result:
        r"""Table Put.

        Wire: ``i\x\u``

        Writes this board's own slave table, including the read-only tables a master cannot write (discrete inputs, input registers): values 0/1 for bits, 0..65535 (or 0x hex, or -32768..-1) for registers

        Sets what a master will read from this board in the slave role.
Discrete inputs and input registers can only be set here (Modbus has no function to write them).
The write is atomic with respect to the slave: a request never sees half of it.

        Table (c coils, d discretes, h holding, i input), start address, values

        Args:
            table: table (string).
            addr: addr (decU16).
            values: values (string).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("u", [encoding.enc_str(table), encoding.enc_int(addr), encoding.enc_str(values)], [])

    def enable(self) -> Result:
        r"""Enable.

        Wire: ``i\x\e``

        When on, the Modbus RTU engine takes UART1 and GPIO8..11 and runs the bus through the RS-485 transceiver in the chosen Role. Turning it on turns SAE J1708 (i\v) off, and turning J1708 on turns Modbus off: they share the port. The UART menu, UART from scripts and serial-LED strips on those pins wait until it is off again. A FreeWili 2 needs the Orca fitted and the header IO voltage at 3.3 V; until then the engine waits and retries

        Modbus and SAE J1708 share the one RS-485 port, so enabling one switches the other off (its Enable is cleared and saved) and says so.
While Modbus runs it owns UART1 (TX GPIO8, RX GPIO9) and the transceiver's DE (GPIO11) and /RE (GPIO10).
Status (s) shows state=run, or state=wait with why= naming what the board is missing (zone6_off, vio_..., no_orca).

        Each call toggles the setting. ``set_enable(on)`` sets it and ``get_enable()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("e", [], [])

    def set_enable(self, on: bool) -> Result:
        r"""Enable: switch it on (True) or off (False).

        Wire: ``i\x\e 1`` / ``i\x\e 0``, then ``i\x\e?`` to confirm the value took (saved on the board like a toggle).

        When on, the Modbus RTU engine takes UART1 and GPIO8..11 and runs the bus through the RS-485 transceiver in the chosen Role. Turning it on turns SAE J1708 (i\v) off, and turning J1708 on turns Modbus off: they share the port. The UART menu, UART from scripts and serial-LED strips on those pins wait until it is off again. A FreeWili 2 needs the Orca fitted and the header IO voltage at 3.3 V; until then the engine waits and retries

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("e", on)

    def get_enable(self) -> Result:
        r"""Enable: read whether it is on (no side effect).

        Wire: ``i\x\e?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("e", ["bool"])

    def role(self, value: int) -> Result:
        r"""Role.

        Wire: ``i\x\o``

        master sends requests (Read, Write, Raw); slave answers requests for its Address from its table and applies broadcast writes; monitor only listens (never drives the bus) and reports every frame as events

        One master per Modbus RTU bus; every other node is a slave or a listener.
master: Read (r), Write (w), Raw (x) and Send With Gap (g) work; this board never answers.
slave: answers unit Address (a) and broadcasts from the table (Table Get / Put); the reply starts 3.5 characters after the request ends.
monitor: listen-only, DE never driven; turn Events (v) on to see the traffic decoded.
A change applies at once (a request in flight ends as off).

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("o", [encoding.enc_int(value)], [])

    def address(self, value: int) -> Result:
        r"""Address.

        Wire: ``i\x\a``

        This board's slave address (unit id) 1..247 in the slave role. Defaults: FreeWili 2 = 2, WILi Industrial badge = 3

        In the slave role the board answers requests whose first byte is this address, and applies broadcasts (unit 0) without answering.
Every slave on a bus needs its own address.
The defaults keep a FreeWili 2 (2) and a badge (3) apart, and clear of the most common factory address 1.

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("a", [encoding.enc_int(value)], [])

    def baud(self, value: int) -> Result:
        r"""Baud.

        Wire: ``i\x\f``

        Bus speed in bits per second, 1200..115200 (default 19200, the Modbus default)

        Every node on the bus must use the same baud, parity and stop bits.
Common values: 9600, 19200, 38400, 57600, 115200.
The inter-frame gap (t3.5) is 3.5 character times up to 19200 baud and a fixed 1.75 ms above it.

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("f", [encoding.enc_int(value)], [])

    def parity(self, value: int) -> Result:
        r"""Parity.

        Wire: ``i\x\p``

        Parity bit: none, even (default, the Modbus default) or odd

        Modbus RTU frames are 8 data bits; the spec default is even parity with 1 stop bit (8E1).
With no parity the spec asks for 2 stop bits, but many devices use 8N1: set Stop Bits (n) to match the device.
A parity mismatch shows up as rxFrameErr in Status (s) on the receiving side.

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("p", [encoding.enc_int(value)], [])

    def stop_bits(self, value: int) -> Result:
        r"""Stop Bits.

        Wire: ``i\x\n``

        Stop bits, 1 (default) or 2

        A character is 1 start bit, 8 data bits, the parity bit (if any) and the stop bits: 10 to 12 bits.
The character time sets the 1.5 / 3.5-character gaps that frame Modbus RTU (t15Us / t35Us in Status).
Use 2 with parity none when the device follows the spec strictly (8N2).

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("n", [encoding.enc_int(value)], [])

    def response_timeout(self, value: int) -> Result:
        r"""Response Timeout.

        Wire: ``i\x\m``

        Master: how long a slave has to START its reply after the request ended, 10..10000 ms (default 500)

        If no reply byte arrives within this time the request ends as timeout and the next one waits for 3.5 characters of silence, so a late reply is dropped (lateDrop in Status), never taken for the next request's answer.
Slow devices or low baud rates may need more; the time counts from the end of the request, not its start.
A reply that started inside the time is always received in full, however long it is.

        Args:
            value: value ().

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("m", [encoding.enc_int(value)], [])

    def termination(self) -> Result:
        r"""Termination.

        Wire: ``i\x\l``

        When on, the 120 ohm bus termination across A/B is switched in while Modbus runs (the badge's photorelay, the Orca's relay). Off by default

        Terminate only the two nodes at the physical ends of a long bus.
Do not combine termination with the 4.7 kOhm bench bias of Bias 5V Pin 13: the 120 ohm load collapses that bias to 30..60 mV, inside the receivers' undefined band. A terminated bus needs a stiffer bias pair (450..650 ohm per side) or devices that bias the bus themselves.
Short bench cables work best with termination off.

        Each call toggles the setting. ``set_termination(on)`` sets it and ``get_termination()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("l", [], [])

    def set_termination(self, on: bool) -> Result:
        r"""Termination: switch it on (True) or off (False).

        Wire: ``i\x\l 1`` / ``i\x\l 0``, then ``i\x\l?`` to confirm the value took (saved on the board like a toggle).

        When on, the 120 ohm bus termination across A/B is switched in while Modbus runs (the badge's photorelay, the Orca's relay). Off by default

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("l", on)

    def get_termination(self) -> Result:
        r"""Termination: read whether it is on (no side effect).

        Wire: ``i\x\l?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("l", ["bool"])

    def bias5v_pin13(self) -> Result:
        r"""Bias 5V Pin 13.

        Wire: ``i\x\b``

        When on, DB15 pin 13 sources 5 V while Modbus runs: the supply for bus bias resistors (4.7 kOhm from pin 13 to pin 4 = A, 4.7 kOhm from pin 12 = B to pin 8 = GND). Off (the default), and whenever Modbus is off or waiting, pin 13 is high impedance and never driven low

        Bias holds an idle bus at a defined level (A above B) so receivers do not read noise between frames. Modbus drives both levels while it transmits, so bias only matters when nobody does.
With the 4.7 kOhm harness the idle level is about +2.6 V with termination off; with a 120 ohm termination it collapses to 30..60 mV, which is undefined - use a 450..650 ohm bias pair on a terminated bus.
Switch this on at exactly one node.
Wiring: DB15 pin 4 is the transceiver's non-inverting A line = Modbus D1, which many devices label B or D+; pin 12 is D0. If a device stays silent, swap A and B.

        Each call toggles the setting. ``set_bias5v_pin13(on)`` sets it and ``get_bias5v_pin13()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("b", [], [])

    def set_bias5v_pin13(self, on: bool) -> Result:
        r"""Bias 5V Pin 13: switch it on (True) or off (False).

        Wire: ``i\x\b 1`` / ``i\x\b 0``, then ``i\x\b?`` to confirm the value took (saved on the board like a toggle).

        When on, DB15 pin 13 sources 5 V while Modbus runs: the supply for bus bias resistors (4.7 kOhm from pin 13 to pin 4 = A, 4.7 kOhm from pin 12 = B to pin 8 = GND). Off (the default), and whenever Modbus is off or waiting, pin 13 is high impedance and never driven low

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("b", on)

    def get_bias5v_pin13(self) -> Result:
        r"""Bias 5V Pin 13: read whether it is on (no side effect).

        Wire: ``i\x\b?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("b", ["bool"])

    def modbus_tcp(self) -> Result:
        r"""Modbus TCP.

        Wire: ``i\x\i``

        Modbus TCP server / gateway on port 502, bound on every network interface (USB network, T1S, T1L), up to 2 clients. Units 255, 0 and this board's Address are answered from its slave table; other units are forwarded to the RS-485 bus when Modbus runs as master. Off by default

        Lets a Modbus TCP client (SCADA, pymodbus, ...) reach this board at its USB, T1S or T1L address, port 502.
Unit 255, 0 or this board's Address reads and writes the slave table, even with Modbus Enable off.
Other units go out on the RS-485 bus only with Modbus enabled as master: exception 0A when it is not, 0B when the slave does not answer.

        Each call toggles the setting. ``set_modbus_tcp(on)`` sets it and ``get_modbus_tcp()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("i", [], [])

    def set_modbus_tcp(self, on: bool) -> Result:
        r"""Modbus TCP: switch it on (True) or off (False).

        Wire: ``i\x\i 1`` / ``i\x\i 0``, then ``i\x\i?`` to confirm the value took (saved on the board like a toggle).

        Modbus TCP server / gateway on port 502, bound on every network interface (USB network, T1S, T1L), up to 2 clients. Units 255, 0 and this board's Address are answered from its slave table; other units are forwarded to the RS-485 bus when Modbus runs as master. Off by default

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("i", on)

    def get_modbus_tcp(self) -> Result:
        r"""Modbus TCP: read whether it is on (no side effect).

        Wire: ``i\x\i?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("i", ["bool"])
