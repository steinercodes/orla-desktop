"""A computer of its own for what must not be tried in the one of the person who develops: the login, the real lock, sleep,
turning off, discs and networks. tests/vm/README.md tells how its disk is made.

Nothing of the real computer is in it: no home, no bus, no disk. It has a network of its own that only goes out.
"""

import json
import os
from pathlib import Path
import select
import shlex
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import time
import unicodedata
import zlib

ROOT = Path(__file__).resolve().parents[2]
PLACE = Path(os.environ.get("ORLA_VM", ROOT / "build/vm"))
DISK = PLACE / "system.raw"
MODULES = PLACE / "modules/usr"  # Of QEMU, when this computer does not have those for the graphics.
# As in tests/vm/configure.sh. Only this machine knows them.
PASSWORDS = {"pessoa": "maré-de-teste-1", "visita": "maré-de-teste-2"}
# Of the Brazilian keyboard of the guest, which has a key for "ç". Each accent is a key before the letter.
KEYS = {" ": ("spc",), "-": ("minus",), "_": ("shift", "minus"), ".": ("dot",), ",": ("comma",), ";": ("slash",), ":": ("shift", "slash"),
        "/": ("ro",), "=": ("equal",), "+": ("shift", "equal"), "ç": ("semicolon",), "\n": ("ret",)}
ACCENTS = {"\u0301": ("bracket_left",), "\u0300": ("shift", "bracket_left"), "\u0303": ("apostrophe",), "\u0302": ("shift", "apostrophe")}


def wait_for(condition, what, timeout=30, pause=0.2):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        found = condition()
        if found:
            return found
        time.sleep(pause)
    raise AssertionError(f"Not within {timeout} s: {what}")


def sound_card(heard):
    """Speakers and a microphone that go nowhere, or the speakers of the sound server around it. These come without a
    microphone: nobody would expect to be recorded."""
    return ["-audiodev", f"{'pipewire' if heard else 'none'},id=sound", "-device", "intel-hda",
            "-device", f"{'hda-output' if heard else 'hda-duplex'},audiodev=sound"]


class Picture:
    """What the monitor shows, as rows of red, green, blue and nothing."""

    def __init__(self, width, height, data):
        self.width, self.height, self.data = width, height, data

    def pixel(self, x, y):
        at = 4 * (y * self.width + x)
        return tuple(self.data[at:at + 3])

    def save(self, path):
        rows = bytearray()
        for y in range(self.height):
            row = self.data[4 * self.width * y:4 * self.width * (y + 1)]
            line = bytearray(3 * self.width)
            for color in range(3):
                line[color::3] = row[color::4]
            rows += b"\0" + line

        def part(kind, content):
            return struct.pack(">I", len(content)) + kind + content + struct.pack(">I", zlib.crc32(kind + content))
        Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", self.width, self.height, 8, 2, 0, 0, 0))
                               + part(b"IDAT", zlib.compress(bytes(rows), 3)) + part(b"IEND", b""))


class Monitor:
    """Reads the pictures over VNC, because QEMU gives those of an accelerated card in no other way."""

    def __init__(self, path):
        self.wire = socket.socket(socket.AF_UNIX)
        self.wire.settimeout(10)
        self.wire.connect(str(path))
        self.read(12)
        self.wire.sendall(b"RFB 003.008\n")
        self.read(self.read(1)[0])
        self.wire.sendall(b"\1")  # Without a password: the socket is in a folder of its own.
        self.read(4)
        self.wire.sendall(b"\1")
        self.width, self.height = struct.unpack(">HH", self.read(4))
        self.read(16)
        self.read(struct.unpack(">I", self.read(4))[0])
        # 32 bits, with red first. The whole picture as it is, and also when its size changes.
        self.wire.sendall(struct.pack(">BxxxBBBBHHHBBBxxx", 0, 32, 24, 0, 1, 255, 255, 255, 0, 8, 16))
        self.wire.sendall(struct.pack(">BxHiii", 2, 3, 0, -223, -308))
        self.data = bytearray(4 * self.width * self.height)

    def read(self, count):
        found = bytearray()
        while len(found) < count:
            more = self.wire.recv(count - len(found))
            if not more:
                raise AssertionError("The monitor of the machine is gone")
            found += more
        return bytes(found)

    def resize(self, width, height):
        """As a person who plugs a monitor of that size, or another one, in the place of this one."""
        self.wire.sendall(struct.pack(">BxHHBxIHHHHI", 251, width, height, 1, 0, 0, 0, width, height, 0))

    def picture(self):
        # Without anything to do, QEMU looks at the screen every three seconds. What a person sends makes it look at once: here
        # the empty content of a clipboard, which goes nowhere.
        self.wire.sendall(struct.pack(">BxxxI", 6, 0))
        time.sleep(0.12)
        while select.select([self.wire], [], [], 0)[0]:  # What came on its own, as a new size.
            self.update()
        whole = False
        while not whole:
            self.wire.sendall(struct.pack(">BBHHHH", 3, 0, 0, 0, self.width, self.height))
            whole = self.update()
        return Picture(self.width, self.height, bytes(self.data))

    def update(self):
        while (kind := self.read(1)[0]) != 0:
            if kind == 1:
                self.read(3)
                self.read(6 * struct.unpack(">H", self.read(2))[0])
            elif kind == 3:
                self.read(3)
                self.read(struct.unpack(">I", self.read(4))[0])
        self.read(1)
        whole = True
        for _ in range(struct.unpack(">H", self.read(2))[0]):
            x, y, width, height, encoding = struct.unpack(">HHHHi", self.read(12))
            if encoding == -308:
                self.read(16 * self.read(4)[0])
            if encoding in (-223, -308):
                self.width, self.height = width, height
                self.data = bytearray(4 * width * height)
                whole = False
                continue
            content = self.read(4 * width * height)
            for row in range(height):
                at = 4 * ((y + row) * self.width + x)
                self.data[at:at + 4 * width] = content[4 * width * row:4 * width * (row + 1)]
        return whole


class Machine:
    """Runs until stop(). What it writes to its disk goes away then, unless "disk" is a file to keep. A new disk begins as
    "base".

    The usual card draws with the one of this computer, but forgets its pictures when the machine sleeps. "VGA" is a simple
    one that remembers them; KWin then draws with the processor. "heard" plays its sound outside.
    """

    def __init__(self, disk=None, base=DISK, size=(1440, 900), show=False, heard=False, card="virtio-vga-gl", options=()):
        self.folder = Path(tempfile.mkdtemp(prefix="orla-vm-", dir=PLACE))
        self.desk = size  # Where the pointer goes: that of all the monitors together.
        self.monitor = None
        self.disk = Path(disk) if disk else self.folder / "disk.qcow2"
        environment = {**os.environ, "QEMU_MODULE_DIR": str(MODULES / "lib/qemu"), "LD_LIBRARY_PATH": str(MODULES / "lib")}
        if not self.disk.exists():
            tool = shutil.which("qemu-img", path=f"{MODULES}/bin:/usr/bin")
            kind = "raw" if Path(base).suffix == ".raw" else "qcow2"
            subprocess.run([tool, "create", "-q", "-f", "qcow2", "-F", kind, "-b", base, self.disk], check=True, env=environment)
        with socket.socket() as free:
            free.bind(("127.0.0.1", 0))
            self.port = free.getsockname()[1]
        for name in ("vmlinuz", "initramfs.img"):
            if not (PLACE / name).exists():
                raise AssertionError(f"{PLACE / name} is missing: tests/vm/README.md")
        accelerated = card.endswith("-gl")
        display = f"gtk,gl={'on' if accelerated else 'off'},zoom-to-fit=off" if show else "egl-headless" if accelerated else "none"
        self.log = open(self.folder / "qemu.log", "w+b")
        self.process = subprocess.Popen([
            "qemu-system-x86_64", "-name", "orla-vm", "-machine", "q35,accel=kvm,smm=off", "-cpu", "host", "-smp", "6", "-m", "4G",
            "-kernel", PLACE / "vmlinuz", "-initrd", PLACE / "initramfs.img",
            "-append", "root=/dev/vda rw console=ttyS0 loglevel=4 systemd.show_status=no",
            "-drive", f"file={self.disk},format=qcow2,if=virtio,cache=unsafe",
            "-vga", "none", "-device", f"{card},id=video,xres={size[0]},yres={size[1]}{',max_outputs=2' if accelerated else ''}",
            "-display", display,
            "-device", "qemu-xhci,id=usb", "-device", "usb-tablet", "-device", "virtio-keyboard-pci",
            "-netdev", f"user,id=net,hostfwd=tcp:127.0.0.1:{self.port}-:22", "-device", "virtio-net-pci,netdev=net,id=card",
            *sound_card(heard),
            # Sleep to memory. The watchdog of the board, that nobody feeds after it, would start the machine again.
            "-global", "ICH9-LPC.disable_s3=0", "-action", "watchdog=none",
            "-serial", f"file:{self.folder / 'serial.log'}", "-monitor", "none",
            *([] if show else ["-vnc", f"unix:{self.folder / 'monitor'}"]),
            *([] if show or not accelerated else ["-vnc", f"unix:{self.folder / 'monitor-1'},id=second,display=video,head=1"]),
            "-qmp", f"unix:{self.folder / 'qmp'},server=on,wait=off", "-run-with", "exit-with-parent=on", *map(str, options)],
            stdin=subprocess.DEVNULL, stdout=self.log, stderr=self.log, env=environment, start_new_session=True)
        try:
            wait_for(lambda: self.process.poll() is not None or (self.folder / "qmp").exists(), "QEMU", 20)
            self.wire = socket.socket(socket.AF_UNIX)
            self.wire.connect(str(self.folder / "qmp"))
            self.lines = self.wire.makefile("r")
            self.lines.readline()
            self.events = []
            self.ask("qmp_capabilities")
        except BaseException as error:
            self.log.seek(0)
            error.add_note(self.log.read().decode(errors="replace")[-2000:])
            self.stop()
            raise

    # --- The computer, from the outside ---

    def ask(self, command, **arguments):
        self.wire.sendall(json.dumps({"execute": command, "arguments": arguments}).encode() + b"\n")
        while True:
            answer = json.loads(self.lines.readline())
            if "event" in answer:
                self.events.append(answer["event"])
            elif "error" in answer:
                raise AssertionError(f"{command}: {answer['error']['desc']}")
            else:
                return answer["return"]

    def is_running(self):
        return self.process.poll() is None

    def state(self):
        return self.ask("query-status")["status"]

    def press(self, *keys, pause=0.05):
        """Together, by the names of QEMU: "meta_l", "ret", "esc", "a"."""
        for down in (True, False):
            for key in keys if down else reversed(keys):
                self.ask("input-send-event", events=[{"type": "key", "data": {"down": down, "key": {"type": "qcode", "data": key}}}])
                time.sleep(0.02)
        time.sleep(pause)

    def type(self, text):
        for character in text:
            letter, *marks = character if character in KEYS else unicodedata.normalize("NFD", character)
            for mark in marks:
                self.press(*ACCENTS[mark])
            self.press(*KEYS.get(letter, ("shift", letter.lower()) if letter.isupper() else (letter,)))

    def move(self, x, y):
        self.ask("input-send-event", events=[
            {"type": "abs", "data": {"axis": axis, "value": round(at * 32767 / whole)}}
            for axis, at, whole in (("x", x, self.desk[0]), ("y", y, self.desk[1]))])

    def click(self, x, y, button="left"):
        self.move(x, y)
        time.sleep(0.15)
        for down in (True, False):
            self.ask("input-send-event", events=[{"type": "btn", "data": {"down": down, "button": button}}])
            time.sleep(0.05)

    def wheel(self, steps):
        """Down, or up when negative, where the pointer is."""
        for _ in range(abs(steps)):
            for down in (True, False):
                self.ask("input-send-event", events=[
                    {"type": "btn", "data": {"down": down, "button": "wheel-down" if steps > 0 else "wheel-up"}}])
            time.sleep(0.05)

    def capture(self, path=None):
        if not self.monitor:
            self.monitor = Monitor(self.folder / "monitor")
        picture = self.monitor.picture()
        if path:
            picture.save(path)
        return picture

    # --- The computer, from the inside ---

    def run(self, command, user="root", check=True, timeout=60):
        """As the administrator, or in the session of a person. Returns what it said."""
        if user != "root":
            command = (f"exec runuser -u {user} -- env XDG_RUNTIME_DIR=/run/user/$(id -u {user}) "
                       f"DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/$(id -u {user})/bus sh -c {shlex.quote(command)}")
        result = subprocess.run(["ssh", *self.ssh_options("-p"), "root@127.0.0.1", command], stdin=subprocess.DEVNULL,
                                capture_output=True, text=True, timeout=timeout)
        if check and result.returncode:
            raise AssertionError(f"{command} ended with {result.returncode}:\n{result.stdout}{result.stderr}")
        return result.stdout

    def send(self, source, target):
        subprocess.run(["scp", "-q", *self.ssh_options("-P"), source, f"root@127.0.0.1:{target}"], check=True,
                       stdin=subprocess.DEVNULL, timeout=120)

    def ssh_options(self, port):
        return ["-F", "none", "-i", PLACE / "key", port, str(self.port), "-o", "StrictHostKeyChecking=no", "-o", "LogLevel=ERROR",
                "-o", f"UserKnownHostsFile={self.folder / 'hosts'}", "-o", "ConnectTimeout=5", "-o", "BatchMode=yes"]

    def answers(self):
        try:
            return self.run("true", timeout=8) == ""
        except (AssertionError, subprocess.TimeoutExpired):
            return False

    def wait_until_it_started(self, timeout=90):
        wait_for(self.answers, "the system", timeout, 0.5)

    def stop(self):
        if self.is_running():
            self.process.terminate()
            try:
                self.process.wait(10)
            except subprocess.TimeoutExpired:
                self.process.kill()
                self.process.wait(5)
        self.log.close()
        shutil.rmtree(self.folder, ignore_errors=True)


if __name__ == "__main__":
    # To use it by hand: python3 tests/vm/machine.py [DISK TO KEEP]
    machine = Machine(disk=sys.argv[1] if len(sys.argv) > 1 else None, show=True)
    print(f"ssh -F none -i {PLACE / 'key'} -p {machine.port} root@127.0.0.1", flush=True)
    try:
        machine.process.wait()
    finally:
        machine.stop()
