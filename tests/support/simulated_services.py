"""Services that a nested session uses instead of those of the computer, so that nothing in it changes them.

Run as a program, it writes the environment that leads to them, one "NAME=value" for each line and an empty line in the
end. Then it obeys the lines of its input until that ends: "stop-sound", "start-sound", "pause-sound", "resume-sound",
"add-output NAME DESCRIPTION", "remove-output NAME" and "tell ORDER", with an order for fake_system.py. It answers each
one with an empty line.
"""

import ctypes
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import threading
import time

from private_runtime import PrivateRuntime

HERE = Path(__file__).resolve().parent
BUS = HERE.parent.parent / "tools/nested-session-bus.conf"

# The devices of the prototype. "node.driver" lets them run without hardware.
DEVICES = """
context.objects = [
    { factory = adapter args = { factory.name = support.null-audio-sink node.name = orla.speakers
        node.description = "Alto-falantes (simulados)" media.class = Audio/Sink audio.position = [ FL FR ]
        node.driver = true priority.driver = 2000 priority.session = 1010 monitor.channel-volumes = true
        device.icon-name = audio-speakers } }
    { factory = adapter args = { factory.name = support.null-audio-sink node.name = orla.monitor
        node.description = "Monitor (simulado)" media.class = Audio/Sink audio.position = [ FL FR ]
        node.driver = true priority.driver = 1900 priority.session = 1000 monitor.channel-volumes = true
        device.icon-name = video-display } }
    { factory = adapter args = { factory.name = support.null-audio-sink node.name = orla.microphone
        node.description = "Microfone (simulado)" media.class = Audio/Source/Virtual audio.position = [ MONO ]
        node.driver = true priority.driver = 1800 priority.session = 1010
        device.icon-name = audio-input-microphone } }
]
"""


def end_with_parent():
    """Asks the kernel for a signal when the process that started this one ends."""
    ctypes.CDLL(None).prctl(1, signal.SIGTERM)


class SimulatedServices:
    """The sound server is the real one, with devices that only exist inside of it. The services of the system, such as
    the one of the network, are invented, on a system bus where there is nothing else."""

    def __init__(self, devices=DEVICES, system=()):
        self.runtime = PrivateRuntime()
        self.processes = {}
        self.system = None
        # What programs asked from the invented services.
        self.asked = []
        self.obeyed = threading.Semaphore(0)
        try:
            self.configuration = self.runtime.path / "config"
            directory = self.configuration / "pipewire/pipewire.conf.d"
            directory.mkdir(parents=True)
            (directory / "devices.conf").write_text(devices)
            # The server may not ask the system for a higher priority, because that is the bus of the computer.
            self.environment = {
                "PIPEWIRE_RUNTIME_DIR": str(self.runtime.path),
                "PULSE_RUNTIME_PATH": str(self.runtime.path / "pulse"),
                "PULSE_SERVER": f"unix:{self.runtime.path / 'pulse/native'}",
                "PIPEWIRE_REMOTE": "pipewire-0",
                "DBUS_SYSTEM_BUS_ADDRESS": f"unix:path={self.runtime.path / 'system-bus'}",
                "ORLA_SERVICE_MODE": "mock",
            }
            self.start_sound()
            if system:
                self.start_system(system)
        except BaseException:
            self.close()
            raise

    def start(self, name, *command):
        environment = {key: value for key, value in os.environ.items()
                       if key not in ("DISPLAY", "WAYLAND_DISPLAY", "DBUS_SESSION_BUS_ADDRESS")}
        environment |= self.environment | {
            "XDG_RUNTIME_DIR": str(self.runtime.path), "XDG_CONFIG_HOME": str(self.configuration),
            "XDG_STATE_HOME": str(self.runtime.path / "state"),
            "DBUS_SESSION_BUS_ADDRESS": f"unix:path={self.runtime.path / 'no-bus'}"}
        self.processes[name] = subprocess.Popen(command, env=environment, start_new_session=True,
                                                preexec_fn=end_with_parent, stdin=subprocess.DEVNULL,
                                                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

    def start_sound(self):
        self.start("pipewire", "pipewire")
        self.wait_for(self.runtime.path / "pipewire-0")
        # The profile without hardware: it never sees the devices of the computer.
        self.start("wireplumber", "wireplumber", "--profile", "policy")
        self.start("pipewire-pulse", "pipewire-pulse")
        self.wait_for(self.runtime.path / "pulse/native")

    def preload(self, build):
        """What the shell itself loads first, so that no password of a test reaches PAM of this computer."""
        library = Path(build) / "tests/services/libfake_conversation.so"
        if not library.exists():
            raise AssertionError(f"There is no {library}")
        return {"LD_PRELOAD": str(library),
                # It has to be before the sanitizer too, which does not like that.
                "ASAN_OPTIONS": ":".join(filter(None, [os.environ.get("ASAN_OPTIONS"), "verify_asan_link_order=0"]))}

    def start_system(self, names):
        self.start("bus", "dbus-daemon", f"--config-file={BUS}", "--nofork",
                   f"--address={self.environment['DBUS_SYSTEM_BUS_ADDRESS']}")
        self.wait_for(self.runtime.path / "system-bus")
        self.system = subprocess.Popen([sys.executable, str(HERE / "fake_system.py"), *names], env=os.environ | self.environment,
                                       stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, start_new_session=True,
                                       preexec_fn=end_with_parent)
        if self.system.stdout.readline() != '["ready"]\n':
            raise AssertionError("The invented services of the system did not start")
        threading.Thread(target=self.follow, args=(self.system.stdout,), daemon=True).start()

    def follow(self, output):
        for line in output:
            what = json.loads(line)
            if what == ["obeyed"]:
                self.obeyed.release()
            else:
                self.asked.append(what)

    def tell(self, *order):
        """What fake_system.py takes, such as "network", "join", "Orla-Casa"."""
        self.system.stdin.write("\t".join(map(str, order)) + "\n")
        self.system.stdin.flush()
        if not self.obeyed.acquire(timeout=10):
            raise AssertionError(f"The invented services did not carry out {order}")

    def was_asked(self, *wanted, patience=5):
        """Whether a program asked for this, and everything that came with it. It forgets what came before that."""
        deadline = time.monotonic() + patience
        while time.monotonic() < deadline:
            for place, one in enumerate(self.asked):
                if one[:len(wanted)] == list(wanted):
                    del self.asked[:place + 1]
                    return one
            time.sleep(0.02)
        return None

    def set_scene(self):
        """As the prototype begins."""
        self.tell("network", "save", "Orla-Casa", "WPA3")
        self.tell("network", "join", "Orla-Casa")
        self.tell("bluetooth", "put", "fone")

    def stop_sound(self):
        for name in ("pipewire-pulse", "wireplumber", "pipewire"):
            self.stop(name)

    def pause_sound(self):
        """It is there, but it does not answer."""
        self.processes["pipewire-pulse"].send_signal(signal.SIGSTOP)

    def resume_sound(self):
        self.processes["pipewire-pulse"].send_signal(signal.SIGCONT)

    def stop(self, name):
        process = self.processes.pop(name)
        process.terminate()
        try:
            process.wait(3)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()

    @staticmethod
    def wait_for(path):
        deadline = time.monotonic() + 10
        while not path.exists():
            if time.monotonic() > deadline:
                raise AssertionError(f"{path.name} did not appear")
            time.sleep(0.02)

    def pactl(self, *arguments):
        """What another program would do, and what the server says."""
        return subprocess.run(["pactl", *map(str, arguments)], env=os.environ | self.environment | {"LC_ALL": "C.UTF-8"},
                              capture_output=True, text=True, check=True, timeout=10).stdout

    def add_output(self, name, description):
        """As a device that a person connects."""
        self.pactl("load-module", "module-null-sink", f"sink_name={name}",
                   f"sink_properties=\"device.description='{description}' device.bus=usb\"")

    def remove_output(self, name):
        for line in self.pactl("list", "short", "modules").splitlines():
            if f"sink_name={name}" in line:
                self.pactl("unload-module", line.split()[0])

    def close(self):
        if self.system:
            self.system.stdin.close()
            self.system.wait(5)
        for name in list(self.processes)[::-1]:
            self.stop(name)
        self.runtime.close()

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()


def main():
    def leave(*_):
        signal.signal(signal.SIGTERM, signal.SIG_IGN)
        sys.exit()

    end_with_parent()
    signal.signal(signal.SIGTERM, leave)
    with SimulatedServices(system=("network", "bluetooth", "power", "discs", "accounts", "hostname", "gdm")) as services:
        services.set_scene()
        print("".join(f"{key}={value}\n" for key, value in services.environment.items()), flush=True)
        for line in sys.stdin:
            command, _, rest = line.rstrip("\n").partition(" ")
            if command == "tell":
                services.tell(rest)
            else:
                getattr(services, command.replace("-", "_"))(*rest.split(" ", 1) if rest else ())
            print(flush=True)
        # The end of the session closes the input and sends the signal at the same time. What is left to do takes longer.
        signal.signal(signal.SIGTERM, signal.SIG_IGN)


if __name__ == "__main__":
    main()
