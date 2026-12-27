"""Minimal Wayland client used to see which globals a compositor offers, optionally from a sandboxed connection."""

import os
from pathlib import Path
import socket
import struct
import tempfile

CONTEXT_MANAGER = "wp_security_context_manager_v1"


def _pad(length):
    return (length + 3) & ~3


def string(text):
    data = text.encode() + b"\0"
    return struct.pack("<I", len(data)) + data.ljust(_pad(len(data)), b"\0")


class Connection:
    def __init__(self, path):
        self.socket = socket.socket(socket.AF_UNIX)
        self.socket.settimeout(5)
        self.socket.connect(str(path))
        self.globals = {}
        self._buffer = b""
        self._next_id = 3
        self.request(1, 1, struct.pack("<I", 2))
        self.roundtrip()

    def new_id(self):
        self._next_id += 1
        return self._next_id - 1

    def request(self, target, opcode, body=b"", fds=()):
        message = struct.pack("<IHH", target, opcode, 8 + len(body)) + body
        if fds:
            socket.send_fds(self.socket, [message], list(fds))
        else:
            self.socket.sendall(message)

    def bind(self, interface, version):
        name, _ = self.globals[interface]
        object_id = self.new_id()
        self.request(2, 0, struct.pack("<I", name) + string(interface) + struct.pack("<II", version, object_id))
        return object_id

    def roundtrip(self):
        callback = self.new_id()
        self.request(1, 0, struct.pack("<I", callback))
        while True:
            data = self.socket.recv(65536)
            if not data:
                raise ConnectionError("Compositor closed the connection")
            self._buffer += data
            while len(self._buffer) >= 8:
                target, opcode, size = struct.unpack_from("<IHH", self._buffer)
                if len(self._buffer) < size:
                    break
                body, self._buffer = self._buffer[8:size], self._buffer[size:]
                if target == 1 and opcode == 0:
                    raise ConnectionError(f"Protocol error: {body!r}")
                if target == 2 and opcode == 0:
                    name, length = struct.unpack_from("<II", body)
                    interface = body[8:8 + length - 1].decode()
                    version = struct.unpack_from("<I", body, 8 + _pad(length))[0]
                    self.globals[interface] = (name, version)
                if target == callback:
                    return

    def close(self):
        self.socket.close()


def visible_globals(path):
    connection = Connection(path)
    try:
        return set(connection.globals)
    finally:
        connection.close()


def sandboxed_globals(path):
    """Globals offered to a client that connects through wp_security_context_v1, as Flatpak does."""
    owner = Connection(path)
    close_read, close_write = os.pipe()
    try:
        with tempfile.TemporaryDirectory(prefix="orla-sandbox-") as directory:
            address = Path(directory) / "wayland"
            with socket.socket(socket.AF_UNIX) as listener:
                listener.bind(str(address))
                listener.listen(1)
                manager = owner.bind(CONTEXT_MANAGER, 1)
                context = owner.new_id()
                owner.request(manager, 1, struct.pack("<I", context), (listener.fileno(), close_read))
                owner.request(context, 1, string("org.orla.proof"))
                owner.request(context, 2, string("org.orla.SandboxedProof"))
                owner.request(context, 3, string("spec-0004"))
                owner.request(context, 4)
                owner.roundtrip()
                return visible_globals(address)
    finally:
        os.close(close_read)
        os.close(close_write)
        owner.close()
