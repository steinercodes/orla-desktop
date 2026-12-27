#!/usr/bin/env python3
"""A window that asks KWin to appear above the lock screen, as any program can. Writes the input it receives."""

import mmap
import os
import struct
import sys

import wayland_wire

SIZE = 300
COLOR = 0xFF00FF00


class Client(wayland_wire.Connection):
    def messages(self):
        """Every event, forever. Roundtrips would discard them."""
        while True:
            while len(self._buffer) >= 8:
                target, opcode, size = struct.unpack_from("<IHH", self._buffer)
                if len(self._buffer) < size:
                    break
                body, self._buffer = self._buffer[8:size], self._buffer[size:]
                yield target, opcode, body
            data = self.socket.recv(65536)
            if not data:
                return
            self._buffer += data


def numbers(*values):
    return struct.pack(f"<{len(values)}I", *values)


def main():
    client = Client(os.path.join(os.environ["XDG_RUNTIME_DIR"], os.environ["WAYLAND_DISPLAY"]))
    client.socket.settimeout(None)
    if "kde_lockscreen_overlay_v1" not in client.globals:
        sys.exit("not offered")
    names = {interface: client.bind(interface, 1) for interface in (
        "wl_compositor", "wl_shm", "wl_seat", "xdg_wm_base", "kde_lockscreen_overlay_v1")}
    surface, shell_surface, toplevel, pointer, keyboard, pool, buffer = (client.new_id() for _ in range(7))

    client.request(names["wl_compositor"], 0, numbers(surface))
    client.request(names["xdg_wm_base"], 2, numbers(shell_surface, surface))
    client.request(shell_surface, 1, numbers(toplevel))
    client.request(names["kde_lockscreen_overlay_v1"], 0, numbers(surface))
    client.request(names["wl_seat"], 0, numbers(pointer))
    client.request(names["wl_seat"], 1, numbers(keyboard))
    client.request(surface, 6)

    length = SIZE * SIZE * 4
    descriptor = os.memfd_create("overlay")
    os.ftruncate(descriptor, length)
    with mmap.mmap(descriptor, length) as pixels:
        pixels.write(numbers(COLOR) * (SIZE * SIZE))
    client.request(names["wl_shm"], 0, numbers(pool, length), (descriptor,))
    client.request(pool, 0, numbers(buffer, 0, SIZE, SIZE, SIZE * 4, 0))

    for target, opcode, body in client.messages():
        if target == 1 and opcode == 0:
            sys.exit(f"protocol error {body!r}")
        elif target == names["xdg_wm_base"]:
            client.request(target, 3, body)
        elif target == shell_surface:
            client.request(shell_surface, 4, body)
            client.request(surface, 1, numbers(buffer, 0, 0))
            client.request(surface, 2, numbers(0, 0, SIZE, SIZE))
            client.request(surface, 6)
            print("READY", flush=True)
        elif target in (pointer, keyboard) and opcode == 3 and body[-4:] == numbers(1):
            print("CLICK" if target == pointer else "KEY", flush=True)


main()
