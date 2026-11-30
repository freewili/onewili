"""Text events: the ``[*name <ts> <seq> <payload...> <0/1>]`` frames a board
sends on its own - bus traffic (Modbus, J1708, CAN, UART ...), knob turns,
stream reports, transfer progress.

Read them with ``OneWili.next_event()`` and ``OneWili.listen()``. Commands do
not discard them: a command clears only stale replies before it is sent
(``Transport.flush_replies``), so events stay queued, in arrival order, until
read - commands and event reads can be interleaved freely.

``Transport.events`` (a queue of raw ``framing.ResponseFrame``) is still
there for older code; both read from the same queue, so use one or the other.
"""
from __future__ import annotations

import queue
import threading
import time
from collections import deque
from dataclasses import dataclass
from typing import Iterator

from . import encoding

# One wait on the transport's queue; keeps a blocking read interruptible by
# Ctrl+C (a bare Queue.get() without a timeout is not, on Windows).
_POLL_S = 0.2
# Events skipped by a filtered read, kept for a later read; past this many
# the oldest go (counted in EventReader.dropped).
BACKLOG_LIMIT = 4096


@dataclass(frozen=True)
class Event:
    """One text event.

    name          event name without the '*' ("modbus", "j1708", "rotary")
    timestamp_ns  board time of the event, nanoseconds
    sequence      the board's frame sequence number (shared with replies;
                  a gap means frames were muted or lost)
    text          the payload text between the sequence and the final 0/1
    success       the final 0/1 (its meaning is per event, e.g. checksum ok)
    fields        {name: value} decoded per the payload the firmware declares
                  for this event, or None (undeclared event, or text that did
                  not decode)
    event_id      the event's stable OneWili ID, -1 when not in the ledger
    raw           the whole frame as received
    """
    name: str
    timestamp_ns: int
    sequence: int
    text: str
    success: bool
    fields: "dict | None" = None
    event_id: int = -1
    raw: str = ""

    @property
    def path(self) -> str:
        """The frame's tag, '*' + name - what Transport.events frames carry."""
        return "*" + self.name

    @property
    def tokens(self) -> "list[str]":
        """The payload text split on whitespace."""
        return self.text.split()

    @classmethod
    def from_frame(cls, frame, specs: "dict | None" = None) -> "Event":
        name = frame.path[1:] if frame.path.startswith("*") else frame.path
        spec = (specs or {}).get(name)
        return cls(name=name, timestamp_ns=frame.timestamp_ns, sequence=frame.sequence,
                   text=frame.response, success=frame.success,
                   fields=decode_fields(spec, frame.response),
                   event_id=spec.get("id", -1) if spec else -1,
                   raw=getattr(frame, "raw", ""))


def decode_fields(spec: "dict | None", text: str) -> "dict | None":
    """{field: value} for an event's payload text per its spec (event_specs),
    or None when there is no field list or the text does not fit it."""
    fields = (spec or {}).get("fields") or []
    if not fields:
        return None
    try:
        values = encoding.decode_returns([code for _, code in fields], text)
    except Exception:
        return None
    if len(fields) == 1:
        values = (values,)
    return dict(zip((name for name, _ in fields), values))


def event_names(paths) -> "set[str] | None":
    """None (every event) or the wanted event names. Accepts a name ("modbus"
    or "*modbus"), a menu object (the events it declares, e.g. dev.io.j1708),
    or an iterable of those."""
    if paths is None:
        return None
    if isinstance(paths, str) or hasattr(paths, "EVENTS"):
        paths = [paths]
    out: "set[str]" = set()
    for p in paths:
        if isinstance(p, str):
            out.add(p[1:] if p.startswith("*") else p)
        else:
            out.update(getattr(p, "EVENTS", {}))
    return out


def _wanted(frame, names) -> bool:
    return names is None or frame.path.lstrip("*") in names


class EventReader:
    """Reads Event objects off a transport's event queue, oldest first."""

    def __init__(self, transport, specs: "dict | None" = None) -> None:
        self._transport = transport
        self._specs = specs or {}
        self._backlog: "deque" = deque()
        self._lock = threading.Lock()
        self.dropped = 0   # backlog overflow (filtered reads left too many behind)

    def _queue(self):
        q = getattr(self._transport, "events", None)
        if q is None:
            raise RuntimeError("this transport delivers no text events")
        return q

    def _stash(self, frame) -> None:
        with self._lock:
            if len(self._backlog) >= BACKLOG_LIMIT:
                self._backlog.popleft()
                self.dropped += 1
            self._backlog.append(frame)

    def _from_backlog(self, names):
        with self._lock:
            for i, frame in enumerate(self._backlog):
                if _wanted(frame, names):
                    del self._backlog[i]
                    return frame
        return None

    def next(self, timeout: "float | None" = None, paths=None) -> "Event | None":
        """The oldest queued event (of `paths`, when given), waiting up to
        `timeout` seconds for one (None: until one comes; 0: no wait).
        Returns None on timeout. Events a filtered read passes over stay
        queued for later reads."""
        names = event_names(paths)
        frame = self._from_backlog(names)
        if frame is not None:
            return Event.from_frame(frame, self._specs)
        q = self._queue()
        deadline = None if timeout is None else time.monotonic() + max(0.0, timeout)
        while True:
            wait = _POLL_S if deadline is None else min(_POLL_S, deadline - time.monotonic())
            try:
                frame = q.get(timeout=wait) if wait > 0 else q.get_nowait()
            except queue.Empty:
                if deadline is not None and time.monotonic() >= deadline:
                    return None
                continue
            if _wanted(frame, names):
                return Event.from_frame(frame, self._specs)
            self._stash(frame)

    def listen(self, paths=None, timeout: "float | None" = None, *,
               duration: "float | None" = None) -> "Iterator[Event]":
        """Yield events as they arrive. Ends once `timeout` seconds pass
        without one, or `duration` seconds after the start (None: never)."""
        end = None if duration is None else time.monotonic() + duration
        while True:
            wait = timeout
            if end is not None:
                left = end - time.monotonic()
                if left <= 0:
                    return
                wait = left if wait is None else min(wait, left)
            event = self.next(wait, paths)
            if event is None:
                return
            yield event

    def clear(self) -> int:
        """Discard every queued event; returns how many."""
        with self._lock:
            count = len(self._backlog)
            self._backlog.clear()
        q = getattr(self._transport, "events", None)
        while q is not None:
            try:
                q.get_nowait()
            except queue.Empty:
                break
            count += 1
        return count
