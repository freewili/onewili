"""SAE J1708 menu - generated from fwMenuJ1708. Do not edit."""
from __future__ import annotations

from result import Result

from .. import encoding
from ..menubase import MenuBase
from ..transport import Transport


class J1708(MenuBase):
    r"""SAE J1708 (``i\v``)."""

    #: Spontaneous event frames this menu emits (match Transport.events
    #: frames by id). payload lists (name, wire_type) pairs.
    EVENTS = {
        "j1708": {"binary": False, "payload": [("arrival_us", "decU64"), ("mid", "hex8"), ("data_bytes", "hexbytes")], "description": "A received J1708 message (Receive Events r on): arrival time in microseconds since boot (when the MID byte completed), the MID, then the rest of the message as received with the checksum last; the frame's final 0/1 says whether the checksum is valid"},
    }

    def show_status(self) -> Result:
        r"""Status.

        Wire: ``i\v\s``

        Prints one line of key=value J1708 engine status: state rxMsg rxErrCsum rxErrFrame rxBytes txMsg txCollision txRetryFail txAborted busIdleUs, then rxEcho rxOverflow txQueued txLate perSent perSkip pinFix why, then bias. state is off, wait (enabled, the board cannot carry J1708 yet; why= says what is missing) or run. bias is DB15 pin 13 (Bias 5V Pin 13, b): on, off, wait:<reason> or off:<reason>. Wire-parseable, append-only

        Prints the J1708 engine status as one line of key=value pairs.
rxMsg counts messages received with a valid checksum, rxErrCsum those with a bad one, rxErrFrame broken ones (a 2..10 bit-time gap inside, a UART error, under 2 or over 21 bytes).
txCollision counts lost arbitrations, txRetryFail messages given up after 8 tries, txAborted attempts stopped for any other reason (read back 1 while driving 0, a late timer, a cancelled send).
busIdleUs is the time since the last character on the bus; rxEcho counts this board's own messages coming back, which are not reported as received.
pinFix counts repairs of pads (and of the pin 13 bias pins) something else had changed. bias is on when pin 13 sources 5 V, off when it is high impedance (both read back from the IO expander), wait:<reason> while the setting is on but pin 13 is not sourcing yet, off:<reason> while high impedance is not confirmed.

        Returns:
            Result: Ok(status: str) or Err(message).
        """
        return self._call("s", [], ["str"])

    def send_message(self, priority: int, mid: int, data_bytes: bytes | bytearray) -> Result:
        r"""Send Message.

        Wire: ``i\v\w``

        Sends one J1708 message and waits (up to 2 s) until it is on the wire: waits for 10 + 2 x priority bit times of bus idle, transmits while reading every bit back, and retries after a lost arbitration (8 tries). Prints the result (sent, lost, fault, timeout, off, full), the attempts used and the checksum it appended

        Sends MID + data + a two's-complement checksum (added here) and waits for the outcome.
result is sent when the whole message went out bit for bit; lost when 8 tries all lost arbitration; fault when they were aborted (bus reads 1 while this board drives 0: no transceiver power, no bias, a wiring fault); timeout after 2 s; off when J1708 is not running.
Priority 1 waits 12 bit times of idle before transmitting, priority 8 waits 26.
Needs Enable (e) on.

        Priority (1..8, 1 highest), MID hex, data bytes hex (1..19; checksum added)

        Args:
            priority: priority (decU8).
            mid: mid (hex8).
            data_bytes: data_bytes (hexbytes).

        Returns:
            Result: Ok(result: str, tries: int, checksum: int) or Err(message).
        """
        return self._call("w", [encoding.enc_int(priority), encoding.enc_hex(mid, 2), encoding.enc_bytes(data_bytes)], ["str", "int", "hex"])

    def queue_message(self, priority: int, mid: int, data_bytes: bytes | bytearray) -> Result:
        r"""Queue Message.

        Wire: ``i\v\k``

        Queues one J1708 message and returns at once (queued, full or off, plus its sequence number); the engine sends it when the bus allows, exactly like Send. Up to 8 messages wait in the queue, sent in order

        Like Send Message (w) but does not wait for the outcome: the counters in Status (s) report it.
Queued messages go out in order, each after its own priority's bus-idle time.
Queueing two messages on two boards while a third message is on the bus makes both start at the same instant: the way to exercise bit-level arbitration.

        Priority (1..8), MID hex, data bytes hex (1..19)

        Args:
            priority: priority (decU8).
            mid: mid (hex8).
            data_bytes: data_bytes (hexbytes).

        Returns:
            Result: Ok(result: str, seq: int) or Err(message).
        """
        return self._call("k", [encoding.enc_int(priority), encoding.enc_hex(mid, 2), encoding.enc_bytes(data_bytes)], ["str", "int"])

    def send_with_gap(self, gap_bits: int, after_byte: int, priority: int, mid: int, data_bytes: bytes | bytearray) -> Result:
        r"""Send With Gap.

        Wire: ``i\v\g``

        Receiver test aid: queues a message with an idle gap of the given number of bit times after one byte. J1708 allows at most 2 bit times between the bytes of a message: a 3..9 bit gap must be counted as a framing error (rxErrFrame) by every receiver, and 10 or more splits it into two messages

        Queues MID + data + checksum like Queue Message (k), but stays idle for gapBits bit times after byte afterByte (0 = after the MID).
Use it to check a receiver's framing: gaps of 1..2 bit times are legal, 3..9 make the message a framing error, 10 or more end it early (the first part then fails its checksum).
Not something a real J1708 node ever sends.

        Gap bit times (1..30), after byte (0 = after the MID), priority, MID hex, data bytes hex

        Args:
            gap_bits: gap_bits (decU8).
            after_byte: after_byte (decU8).
            priority: priority (decU8).
            mid: mid (hex8).
            data_bytes: data_bytes (hexbytes).

        Returns:
            Result: Ok(result: str, seq: int) or Err(message).
        """
        return self._call("g", [encoding.enc_int(gap_bits), encoding.enc_int(after_byte), encoding.enc_int(priority), encoding.enc_hex(mid, 2), encoding.enc_bytes(data_bytes)], ["str", "int"])

    def receive_events(self, mode: int) -> Result:
        r"""Receive Events.

        Wire: ``i\v\r``

        Turns the received-message console events on or off: [*j1708 <ts> <seq> <arrival_us> <mid> <hex bytes...> <csumOk>]. Mode 1 reports messages from other nodes, mode 2 also this board's own as its receiver heard them

        With events on, every message received from another node is reported once it is complete (10 bit times of bus idle).
arrival_us is the board's microsecond clock when the MID byte completed; the hex bytes are the rest of the message with the checksum last; the frame ends with 1 when the checksum is valid.
Mode 2 adds this board's own successfully sent messages (still counted as rxEcho, not rxMsg). Events are off at boot.

        Enter 0 off, 1 received messages, 2 received + this board's own

        Args:
            mode: mode (decU8).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("r", [encoding.enc_int(mode)], [])

    def clear_counters(self) -> Result:
        r"""Clear Counters.

        Wire: ``i\v\c``

        Zeros every J1708 counter in Status (s). The engine, the queue and the periodic slots are unaffected

        Sets rxMsg, rxErrCsum, rxErrFrame, rxBytes, txMsg, txCollision, txRetryFail, txAborted and the appended counters back to 0.
Messages already queued still go out.
The periodic slots' own sent counts (Periodic List) are not reset.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("c", [], [])

    def periodic_set(self, slot: int, period_ms: int, priority: int, mid: int, data_bytes: bytes | bytearray) -> Result:
        r"""Periodic Set.

        Wire: ``i\v\p``

        Sets one of 8 periodic transmit slots and enables it: the message (checksum added) is queued every period. The slots are not saved and are off at boot

        Each enabled slot queues its message once per period, on a fixed schedule: a late main loop catches up rather than drifting.
If the queue is full when a slot is due its turn is skipped and counted (perSkip in Status).
Periodic Enable (o) switches slots on and off, Periodic List (l) shows them.

        Slot (1..8), period ms (10..3600000), priority, MID hex, data bytes hex

        Args:
            slot: slot (decU8).
            period_ms: period_ms (decU32).
            priority: priority (decU8).
            mid: mid (hex8).
            data_bytes: data_bytes (hexbytes).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("p", [encoding.enc_int(slot), encoding.enc_int(period_ms), encoding.enc_int(priority), encoding.enc_hex(mid, 2), encoding.enc_bytes(data_bytes)], [])

    def periodic_enable(self, slot: int, enable: bool) -> Result:
        r"""Periodic Enable.

        Wire: ``i\v\o``

        Turns a periodic slot (or, with slot 0, every slot that has been set) on or off without changing its message

        Enables or disables periodic slots that Periodic Set (p) has filled.
Slot 0 applies to every set slot at once.
A slot that is turned on sends its first message straight away.

        Slot (1..8, 0 = every set slot), then 1 to enable or 0 to disable

        Args:
            slot: slot (decU8).
            enable: enable (bool).

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("o", [encoding.enc_int(slot), encoding.enc_bool(enable)], [])

    def periodic_list(self) -> Result:
        r"""Periodic List.

        Wire: ``i\v\l``

        Lists the periodic slots that have been set, one token each: slot:on|off:periodMs:priority:hex bytes (MID, data, checksum):sent, or none

        Prints one space-separated token per set slot.
Each token is slot:on|off:periodMs:priority:hexbytes:sent, the hex bytes being the whole message as sent (MID first, checksum last).
sent counts the messages that slot has queued since it was set.

        Returns:
            Result: Ok(slots: str) or Err(message).
        """
        return self._call("l", [], ["str"])

    def enable(self) -> Result:
        r"""Enable.

        Wire: ``i\v\e``

        When on, the J1708 engine takes UART1 and GPIO8..11 and runs the bus through the RS-485 transceiver (termination off, bias from the bus): 9600 baud, dominant-only drive, bit-level arbitration. The UART menu, UART from scripts and serial-LED strips on those pins wait until it is off again. A FreeWili 2 needs the Orca fitted and the header IO voltage at 3.3 V; until then the engine waits and retries

        Each call toggles the setting. ``set_enable(on)`` sets it and ``get_enable()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("e", [], [])

    def set_enable(self, on: bool) -> Result:
        r"""Enable: switch it on (True) or off (False).

        Wire: ``i\v\e 1`` / ``i\v\e 0``, then ``i\v\e?`` to confirm the value took (saved on the board like a toggle).

        When on, the J1708 engine takes UART1 and GPIO8..11 and runs the bus through the RS-485 transceiver (termination off, bias from the bus): 9600 baud, dominant-only drive, bit-level arbitration. The UART menu, UART from scripts and serial-LED strips on those pins wait until it is off again. A FreeWili 2 needs the Orca fitted and the header IO voltage at 3.3 V; until then the engine waits and retries

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("e", on)

    def get_enable(self) -> Result:
        r"""Enable: read whether it is on (no side effect).

        Wire: ``i\v\e?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("e", ["bool"])

    def bias5v_pin13(self) -> Result:
        r"""Bias 5V Pin 13.

        Wire: ``i\v\b``

        When on, DB15 pin 13 sources 5 V while J1708 runs: the supply for the bus bias resistors (4.7 kOhm from pin 13 to pin 4 = A, 4.7 kOhm from pin 12 = B to pin 8 = GND). Off (the default), and whenever J1708 is off or waiting, pin 13 is high impedance; it is never driven low, so several boards' pin 13 can share one wire and only the board(s) with this on supply it. Status (s) reports bias=on, off or wait:<reason>

        J1708 is recessive-biased: idle (a 1 bit) is A held above B by resistors, and a node only drives the 0 bits. This setting turns DB15 pin 13 into the 5 V source for that bias, through two resistors in the harness:
4.7 kOhm from pin 13 to pin 4 (A)
4.7 kOhm from pin 12 (B) to pin 8 (GND)
With it off, and whenever J1708 is not running, pin 13 is high impedance: it never pulls the wire low, so pin 13 of several boards may be wired together and only the board(s) with Bias on supply the 5 V.
On the WILi Industrial badge the 5 V comes from the CAN rail (3V3_S4), switched on if needed; on a FreeWili 2 it is the Orca's 5 V.
Status (s) shows bias=on (5 V, read back from the IO expander), off (high impedance, read back), wait:<reason> (on, but not sourcing yet: J1708 off or waiting, or the board's reason) or off:<reason> (high impedance not confirmed yet).

        Each call toggles the setting. ``set_bias5v_pin13(on)`` sets it and ``get_bias5v_pin13()`` reads it.

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._call("b", [], [])

    def set_bias5v_pin13(self, on: bool) -> Result:
        r"""Bias 5V Pin 13: switch it on (True) or off (False).

        Wire: ``i\v\b 1`` / ``i\v\b 0``, then ``i\v\b?`` to confirm the value took (saved on the board like a toggle).

        When on, DB15 pin 13 sources 5 V while J1708 runs: the supply for the bus bias resistors (4.7 kOhm from pin 13 to pin 4 = A, 4.7 kOhm from pin 12 = B to pin 8 = GND). Off (the default), and whenever J1708 is off or waiting, pin 13 is high impedance; it is never driven low, so several boards' pin 13 can share one wire and only the board(s) with this on supply it. Status (s) reports bias=on, off or wait:<reason>

        Returns:
            Result: Ok(None) or Err(message).
        """
        return self._set_bool("b", on)

    def get_bias5v_pin13(self) -> Result:
        r"""Bias 5V Pin 13: read whether it is on (no side effect).

        Wire: ``i\v\b?``

        Returns:
            Result: Ok(bool) or Err(message).
        """
        return self._query("b", ["bool"])
