"""The public events API and the boolean-setting accessors, against a fake board.

FakeBoard is a real Transport (real queues, real FrameRouter) whose send()
answers like the firmware's generic settings path instead of a serial port:
"<path>" toggles, "<path> 1|0" sets (legacy=True: toggles on any argument, as
firmware before explicit on/off values did), "<path>?" reads. Events are
injected as console lines, before, between and during commands.
"""
from __future__ import annotations

import threading
import time

import pytest

from onewili import Event, OneWili
from onewili.menubase import MenuBase
from onewili.transport import Transport


class FakeBoard(Transport):
    def __init__(self, legacy: bool = False) -> None:
        super().__init__("FAKE")
        self.legacy = legacy
        self.settings = {"i\\x\\e": False, "i\\x\\b": True, "i\\v\\e": False}
        self.sent: "list[str]" = []
        self.seq = 0
        self.events_during_next_command: "list[str]" = []

    # -- the wire ---------------------------------------------------------
    def open(self) -> None:
        pass

    def close(self) -> None:
        pass

    def _next_seq(self) -> int:
        self.seq += 1
        return self.seq

    def line(self, text: str) -> None:
        self._router.route(text)

    def event(self, name: str, payload: str, ok: int = 1) -> int:
        seq = self._next_seq()
        self.line(f"[*{name} 00000000000003E8 {seq} {payload} {ok}]")
        return seq

    def reply(self, path: str, body: str, ok: bool = True) -> None:
        self.line(f"[{path} 00000000000007D0 {self._next_seq()} {body} {int(ok)}]")

    def send(self, command: str) -> None:
        self.sent.append(command)
        for payload in self.events_during_next_command:   # events racing the reply
            self.event("modbus", payload)
        self.events_during_next_command = []
        path, _, arg = command.partition(" ")
        if path.endswith("?"):
            path = path[:-1]
            if path in self.settings:
                self.reply(path, "1" if self.settings[path] else "0")
            else:
                self.reply(path, "unknown", ok=False)
            return
        if path in self.settings:
            words = {"1": True, "on": True, "true": True, "0": False, "off": False, "false": False}
            if not arg or self.legacy:
                self.settings[path] = not self.settings[path]
            elif arg.lower() in words:
                self.settings[path] = words[arg.lower()]
            else:
                self.reply(path, "Invalid", ok=False)
                return
            self.reply(path, "Ok")
            return
        self.reply(path, "state=run")   # any other command: a status-like reply


@pytest.fixture
def board():
    return FakeBoard()


@pytest.fixture
def dev(board):
    return OneWili(transport=board).open()


# -- events survive commands ---------------------------------------------------

def test_an_event_queued_before_a_command_survives_it(dev, board):
    board.event("j1708", "1234 80 54 6E 0A", ok=1)
    assert dev.io.j1708.show_status().is_ok()
    ev = dev.next_event(timeout=0)
    assert isinstance(ev, Event)
    assert ev.name == "j1708" and ev.path == "*j1708"
    assert ev.text == "1234 80 54 6E 0A"
    assert ev.success is True


def test_events_racing_a_reply_are_kept_and_the_reply_still_matches(dev, board):
    board.events_during_next_command = ["rx req 1 2 01 03", "rx rsp 3 4 01 03"]
    res = dev.io.modbus.show_status()
    assert res.is_ok() and "state=run" in res.ok()
    texts = [e.text for e in dev.listen(timeout=0)]
    assert texts == ["rx req 1 2 01 03", "rx rsp 3 4 01 03"]


def test_event_order_is_arrival_order_across_interleaved_commands(dev, board):
    seqs = [board.event("rotary", f"1 {i} 1 0") for i in range(3)]
    dev.io.modbus.get_enable()
    seqs.append(board.event("rotary", "1 3 1 0"))
    dev.io.modbus.show_status()
    got = [e.sequence for e in dev.listen("rotary", timeout=0)]
    assert got == seqs
    assert got == sorted(got)


def test_no_event_returns_none_after_the_timeout(dev):
    t0 = time.monotonic()
    assert dev.next_event(timeout=0.3) is None
    assert 0.25 <= time.monotonic() - t0 < 2.0
    t0 = time.monotonic()
    assert dev.next_event(timeout=0) is None
    assert time.monotonic() - t0 < 0.2


def test_a_blocking_read_wakes_when_an_event_arrives(dev, board):
    threading.Timer(0.3, board.event, args=("j1708", "1 80 00")).start()
    ev = dev.next_event()            # timeout=None: waits
    assert ev is not None and ev.name == "j1708"


# -- filtering -------------------------------------------------------------------

def test_filtered_read_leaves_other_events_queued_in_order(dev, board):
    board.event("modbus", "rx req 1 2 01")
    board.event("j1708", "5 80 00")
    board.event("modbus", "rx rsp 3 4 01")
    assert dev.next_event(timeout=0, paths="j1708").text == "5 80 00"
    assert dev.next_event(timeout=0, paths="j1708") is None
    assert [e.text for e in dev.listen(timeout=0)] == ["rx req 1 2 01", "rx rsp 3 4 01"]


def test_paths_take_star_names_lists_and_menu_objects(dev, board):
    board.event("uart1", "41 42")
    board.event("j1708", "5 80 00")
    board.event("modbus", "rx req 1 2 01")
    assert dev.next_event(timeout=0, paths=dev.io.modbus).name == "modbus"   # its EVENTS
    assert dev.next_event(timeout=0, paths=["*j1708", "nothing"]).name == "j1708"
    assert dev.next_event(timeout=0).name == "uart1"


def test_listen_duration_ends_the_iteration(dev, board):
    board.event("j1708", "1 80 00")
    t0 = time.monotonic()
    got = list(dev.listen("j1708", duration=0.3))
    assert [e.name for e in got] == ["j1708"]
    assert 0.25 <= time.monotonic() - t0 < 2.0


def test_commands_inside_a_listen_loop_lose_nothing(dev, board):
    for i in range(5):
        board.event("rotary", f"1 {i} 1 0")
    seen = []
    for ev in dev.listen("rotary", timeout=0.1):
        seen.append(int(ev.tokens[1]))
        assert dev.io.modbus.show_status().is_ok()      # a command between reads
        if len(seen) == 2:
            board.event("rotary", "1 99 1 0")            # and one arriving meanwhile
    assert seen == [0, 1, 2, 3, 4, 99]


def test_clear_events_counts_backlog_and_queue(dev, board):
    board.event("modbus", "a")
    board.event("j1708", "1 80 00")
    board.event("modbus", "b")
    assert dev.next_event(timeout=0, paths="j1708") is not None   # leaves 2 queued
    board.event("uart1", "41")
    assert dev.clear_events() == 3
    assert dev.next_event(timeout=0) is None


# -- the Event object --------------------------------------------------------------

def test_declared_fields_decode_and_undeclared_do_not(dev, board):
    board.event("j1708", "1234567 80 54 6E 0A", ok=0)
    board.event("modbus", "rx rsp 100 250 01 03 02 00 2A 39 85")
    board.event("rotary", "1 5 1 0")
    board.event("j1708", "garbage")
    j, m, r, bad = (dev.next_event(timeout=0) for _ in range(4))
    assert j.fields == {"arrival_us": 1234567, "mid": 0x80, "data_bytes": bytes([0x54, 0x6E, 0x0A])}
    assert j.success is False
    assert j.event_id == 62
    assert m.fields["src"] == "rx" and m.fields["kind"] == "rsp"
    assert m.fields["start_us_or_addr"] == 100 and m.fields["end_us_or_count"] == 250
    assert m.fields["data_bytes"] == bytes.fromhex("010302002A3985")
    assert r.fields is None and r.event_id == -1 and r.tokens == ["1", "5", "1", "0"]
    assert bad.fields is None and bad.text == "garbage"
    assert r.raw == "[*rotary 00000000000003E8 3 1 5 1 0 1]"
    assert r.timestamp_ns == 1000


def test_zoomio_chunk_decodes_all_six_fields(dev, board):
    # The generated spec (MenuX/fwMenuZoomIOConfig.h -> event_specs.py) must
    # match rpZoomIOTextSink's payload: status startNs durationNs length
    # offset hex... -- startNs is signed, and a chunk carries only its slice.
    board.event("zoomio", "1 -2500 1000 70 64 0A 0B 0C 0D 0E 0F")
    board.event("zoomio", "0 34000000000000 18446744073709551615 0 0")
    chunk, empty = (dev.next_event(timeout=0) for _ in range(2))
    assert chunk.event_id == 34
    assert chunk.fields == {"status": 1, "start_ns": -2500, "duration_ns": 1000,
                            "length": 70, "offset": 64,
                            "data_bytes": bytes.fromhex("0A0B0C0D0E0F")}
    assert empty.fields == {"status": 0, "start_ns": 34000000000000,
                            "duration_ns": 2**64 - 1, "length": 0, "offset": 0,
                            "data_bytes": b""}


def test_zoomio_report_binary_frame_decodes():
    # The generated decoder (Fw2BinaryAPI.h apiFrame_zoomioReport ->
    # binary_events.py) against a frame laid out like rpZoomIOBinarySink's:
    # 24-byte struct, then 5 data bytes zero-padded to 8.
    import struct
    from onewili import binary_events, binary_framing
    payload = struct.pack("<QQHBBI", 123456789, 2000, 5, 1, 0, 0) + bytes([1, 2, 3, 4, 5, 0, 0, 0])
    frame = struct.pack("<4sHHI", b"WILI", 0, 3, len(payload)) + payload
    raw, = binary_framing.Parser().feed(b"\x00junk" + frame)
    name, size, decode = binary_events.DECODERS[raw.header_type]
    assert (name, size) == ("zoomioReport", -24)
    ev = decode(raw.payload, raw.error)
    assert (ev.time_stamp_ns, ev.duration_ns, ev.length, ev.status) == (123456789, 2000, 5, 1)
    assert ev.sample_data[:ev.length] == bytes([1, 2, 3, 4, 5])
    assert ev.sample_data[ev.length:] == b"\x00\x00\x00"
    with pytest.raises(ValueError):
        decode(raw.payload + b"\x00", False)          # a torn word is refused


# -- compatibility -------------------------------------------------------------------

def test_the_raw_transport_queue_still_carries_event_frames(dev, board):
    board.event("j1708", "1 80 00")
    dev.io.modbus.show_status()
    frame = board.events.get_nowait()
    assert frame.path == "*j1708" and frame.response == "1 80 00"


def test_flush_queues_still_flushes_everything(board):
    board.event("j1708", "1 80 00")
    board.reply("i\\x\\s", "stale")
    board.flush_queues()
    assert board.events.empty() and board.frames.empty()


class OldStyleTransport:
    """A custom transport from before flush_replies: commands fall back to
    flush_queues() and keep working."""

    def __init__(self) -> None:
        self.flushed = 0

    def flush_queues(self) -> None:
        self.flushed += 1

    def send(self, cmd: str) -> None:
        self.cmd = cmd

    def wait_frame(self, timeout: float):
        from onewili import framing
        return framing.ResponseFrame.parse(f"[{self.cmd.rstrip('?')} 0 1 1 1]")


def test_a_transport_without_flush_replies_still_works():
    t = OldStyleTransport()
    menu = MenuBase(t, "i\\x")
    assert menu._query("e", ["bool"]).ok() is True
    assert t.flushed == 1


# -- boolean settings -----------------------------------------------------------------

def test_set_sends_an_explicit_value_then_reads_it_back(dev, board):
    mb = dev.io.modbus
    assert mb.set_enable(True).is_ok()
    assert board.sent == ["i\\x\\e 1", "i\\x\\e?"]
    assert board.settings["i\\x\\e"] is True
    assert mb.set_enable(True).is_ok()                  # idempotent, unlike the toggle
    assert board.settings["i\\x\\e"] is True
    assert mb.set_bias5v_pin13(False).is_ok()
    assert board.sent[-2:] == ["i\\x\\b 0", "i\\x\\b?"]
    assert board.settings["i\\x\\b"] is False


def test_get_reads_without_changing(dev, board):
    board.settings["i\\v\\e"] = True
    assert dev.io.j1708.get_enable().ok() is True
    assert board.sent == ["i\\v\\e?"]
    board.settings["i\\v\\e"] = False
    assert dev.io.j1708.get_enable().ok() is False
    assert board.settings["i\\v\\e"] is False


def test_the_toggle_method_still_toggles(dev, board):
    assert dev.io.modbus.enable().is_ok()
    assert board.sent == ["i\\x\\e"]
    assert board.settings["i\\x\\e"] is True


def test_set_on_legacy_firmware_reports_err_instead_of_a_wrong_ok():
    board = FakeBoard(legacy=True)
    board.settings["i\\x\\e"] = True
    dev = OneWili(transport=board).open()
    res = dev.io.modbus.set_enable(True)                 # legacy firmware toggles it off
    assert res.is_err()
    assert "is off after setting it on" in res.err()
    assert "i\\x\\e" in res.err()


def test_a_refused_read_is_an_err(dev, board):
    del board.settings["i\\x\\e"]
    assert dev.io.modbus.get_enable().is_err()
