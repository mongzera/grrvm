#!/usr/bin/env python3
"""Send a GRRVM Host Protocol v1 (GHP v1) control command to a Pico.

By default this sends RESTART (0x11), which asks the running device to stop
and re-run the program stored in flash. Use --command reexecute (0x12) to
ask it to execute the stored program now.

Transport follows the same pyserial/termios fallback as tools/upload_grr.py.

Usage:
    python3 tools/restart-runtime.py /dev/ttyACM0
    python3 tools/restart-runtime.py COM5 --command reexecute
"""

import argparse
import os
import struct
import sys
import time
import zlib

GHP_MAGIC0 = 0x47
GHP_MAGIC1 = 0x48
GHP_VERSION = 1
GHP_ORIGIN_HOST = 0

GHP_CODE_RESTART = 0x11
GHP_CODE_REEXECUTE = 0x12

COMMANDS = {
    "restart": GHP_CODE_RESTART,
    "reexecute": GHP_CODE_REEXECUTE,
}


def build_frame(code: int) -> bytes:
    # CRC-32 (IEEE 802.3) over version..payload (payload is empty here).
    crc_input = struct.pack("<BBBB", GHP_VERSION, GHP_ORIGIN_HOST, code, 0)
    crc = zlib.crc32(crc_input) & 0xFFFFFFFF
    return (
        bytes([GHP_MAGIC0, GHP_MAGIC1])
        + crc_input
        + struct.pack("<I", 0)   # payload_size
        + struct.pack("<I", crc)
    )


class SerialTransport:
    def __init__(self, port: str, baud: int, timeout: float):
        self._pyserial = None
        self._fd = None
        self._buf = b""
        self._timeout = timeout

        try:
            import serial  # type: ignore

            self._pyserial = serial.Serial(port, baud, timeout=timeout)
            return
        except ImportError:
            pass

        if os.name != "posix":
            raise SystemExit(
                "error: pyserial is required on this platform "
                "(pip install pyserial), or run on a POSIX system."
            )

        import select
        import termios
        import tty

        self._select = select
        self._fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
        attrs = termios.tcgetattr(self._fd)
        tty.setraw(self._fd)
        termios.tcsetattr(self._fd, termios.TCSANOW, attrs)

    def write(self, data: bytes) -> None:
        if self._pyserial is not None:
            self._pyserial.write(data)
            self._pyserial.flush()
            return
        total = 0
        while total < len(data):
            try:
                total += os.write(self._fd, data[total:])
            except BlockingIOError:
                self._select.select([], [self._fd], 1.0)

    def _read_some(self) -> bytes:
        if self._pyserial is not None:
            waiting = self._pyserial.in_waiting
            return self._pyserial.read(max(waiting, 1)) if waiting else b""
        ready, _, _ = self._select.select([self._fd], [], self._timeout)
        if not ready:
            return b""
        try:
            return os.read(self._fd, 4096)
        except BlockingIOError:
            return b""

    def drain(self, seconds: float = 0.2) -> None:
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            chunk = self._read_some()
            if not chunk:
                continue

    def read_for(self, seconds: float) -> bytes:
        out = b""
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            chunk = self._read_some()
            if chunk:
                out += chunk
        return out

    def close(self) -> None:
        if self._pyserial is not None:
            self._pyserial.close()
        elif self._fd is not None:
            os.close(self._fd)


def fail(message: str, code: int = 1):
    print(f"error: {message}", file=sys.stderr)
    sys.exit(code)


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Send a GHP v1 restart/re-execute command to a GRRVM Pico."
    )
    parser.add_argument("port", help="serial port, e.g. /dev/ttyACM0 or COM5")
    parser.add_argument("--baud", type=int, default=115200,
                        help="baud rate (ignored by USB CDC; default 115200)")
    parser.add_argument("--command", choices=sorted(COMMANDS), default="restart",
                        help="control command to send (default: restart)")
    parser.add_argument("--wait", type=float, default=0.5,
                        help="seconds to wait for device output after sending")
    parser.add_argument("--timeout", type=float, default=2.0,
                        help="serial read timeout in seconds")
    args = parser.parse_args()

    code = COMMANDS[args.command]
    frame = build_frame(code)
    print(f"port:     {args.port}")
    print(f"command:  {args.command} (0x{code:02X})")
    print(f"frame:    {frame.hex(' ')}")

    transport = SerialTransport(args.port, args.baud, args.timeout)
    try:
        transport.drain()
        transport.write(frame)
        output = transport.read_for(args.wait)
    finally:
        transport.close()

    if output:
        try:
            print(output.decode("utf-8", errors="replace"), end="")
        except Exception:
            print(output.hex(" "))
    print(f"sent {args.command} command ({len(frame)} bytes)")


if __name__ == "__main__":
    main()