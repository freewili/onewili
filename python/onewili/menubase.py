"""Base class for generated menu bindings."""
from __future__ import annotations

from result import Err, Ok, Result

from . import encoding
from .transport import DEFAULT_TIMEOUT, Transport


class MenuBase:
    def __init__(self, transport: Transport, nav_path: str) -> None:
        self._transport = transport
        self._nav_path = nav_path  # hotkeys from the root, e.g. "i\\j"

    def _path(self, hotkey: str) -> str:
        return f"{self._nav_path}\\{hotkey}" if self._nav_path else hotkey

    def _call(self, hotkey: str, args: "list[str]", returns: "list[str]",
              timeout: float = DEFAULT_TIMEOUT) -> Result:
        path = self._path(hotkey)
        cmd = path
        if args:
            cmd += " " + " ".join(args)
        return self._exchange(cmd, path, returns, timeout)

    def _query(self, hotkey: str, returns: "list[str]",
               timeout: float = DEFAULT_TIMEOUT) -> Result:
        """A setting's current value: '<path>?' reads it without changing it."""
        path = self._path(hotkey)
        return self._exchange(path + "?", path, returns, timeout)

    def _set_bool(self, hotkey: str, on: bool, timeout: float = DEFAULT_TIMEOUT) -> Result:
        """Set a boolean setting to `on` ('<path> 1' / '<path> 0'), then read it
        back. The read-back is what makes Ok trustworthy: firmware older than
        explicit boolean settings toggles on any argument, and a setting hook
        may refuse a value."""
        res = self._call(hotkey, [encoding.enc_bool(on)], [], timeout)
        if res.is_err():
            return res
        now = self._query(hotkey, ["bool"], timeout)
        if now.is_err():
            return now
        if now.ok() != bool(on):
            want, got = ("on", "off") if on else ("off", "on")
            return Err(f"'{self._path(hotkey)}' is {got} after setting it {want} (firmware "
                       "without explicit on/off settings toggles instead; update it)")
        return Ok(None)

    def _flush_replies(self) -> None:
        # Stale replies only: queued events survive commands. A transport
        # without flush_replies (custom/older ones) falls back to flushing all.
        flush = getattr(self._transport, "flush_replies", None)
        (flush if flush is not None else self._transport.flush_queues)()

    def _exchange(self, cmd: str, path: str, returns: "list[str]",
                  timeout: float = DEFAULT_TIMEOUT) -> Result:
        self._flush_replies()
        self._transport.send(cmd)
        frame = self._transport.wait_frame(timeout)
        if frame is None:
            return Err(f"timeout waiting for response to {cmd!r}")
        # The firmware echoes szMenuPrefix + the menu char. A mismatch means the
        # responding menu's prefix disagrees with the path we navigated, so the
        # frame cannot be trusted to belong to this command.
        if frame.path != path:
            # Not !r: repr() would double each backslash in these paths (e.g.
            # "i\\j\\s" -> "i\\\\j\\\\s"), making the message misleading about
            # what actually arrived on the wire.
            return Err(
                f"{cmd!r} got a response echoing path '{frame.path}', expected "
                f"'{path}'; the firmware menu prefix disagrees with the API tree")
        if not frame.success:
            return Err(f"{cmd!r} failed: {frame.response}")
        if not returns:
            return Ok(None)
        try:
            return Ok(encoding.decode_returns(returns, frame.response))
        except Exception as exc:  # short/odd responses decode defensively
            return Err(f"could not decode response {frame.response!r}: {exc}")
