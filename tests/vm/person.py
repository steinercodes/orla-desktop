"""A person in front of the virtual machine: enters, looks at the windows, locks and unlocks."""

import fcntl
import hashlib
import json
import os
from pathlib import Path
import shutil
import sys
import time

from machine import DISK, PASSWORDS, PLACE, ROOT, Machine, wait_for

OUTPUT = ROOT / "build/vm-pictures"
APPLICATIONS = ("Files", "Notes", "Calculator", "Clock", "Calendar", "Gallery", "Player", "Notices", "Settings")
NAMES = ("Arquivos", "Notas", "Calculadora", "Relógio", "Calendário", "Galeria", "Mídia", "Avisos", "Configurações")


def package():
    """The one to prove: ORLA_PACKAGE, or that of packages/build.sh."""
    given = os.environ.get("ORLA_PACKAGE")
    found = [Path(given)] if given else sorted((ROOT / "build/package").glob("orla-desktop-*.pkg.tar.zst"))
    if not found:
        raise AssertionError("There is no package: packages/build.sh")
    return found[-1].resolve()


def installed_disk():
    """A disk where the package is installed, for the others to begin with. Made once for each package."""
    # A disk that others begin with never changes. That of another package has another name.
    disk = PLACE / f"installed-{hashlib.sha256(package().read_bytes()).hexdigest()[:12]}.qcow2"
    with open(PLACE / "installed.lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)  # The tests may run at the same time.
        if not disk.exists():
            new = PLACE / "installing.qcow2"
            new.unlink(missing_ok=True)
            person = Person(disk=new, base=DISK)
            try:
                person.wait_until_it_started()
                person.install()
                person.choose_orla()
                person.turn_off()
            finally:
                person.stop()
            for old in PLACE.glob("installed-*.qcow2"):
                old.unlink()
            new.replace(disk)
    return disk


class Person(Machine):
    def __init__(self, name="pessoa", **options):
        kept = options.get("disk")
        if "base" not in options and not (kept and Path(kept).exists()):
            options["base"] = installed_disk()
            if kept:
                shutil.copy(options["base"], kept)  # It goes on when there is another package.
        super().__init__(**options)
        self.name = name

    # --- The package ---

    def install(self):
        self.send(package(), "/root/orla.pkg.tar.zst")
        return self.run("pacman -U --noconfirm /root/orla.pkg.tar.zst 2>&1", timeout=120)

    def choose_orla(self):
        """What GDM keeps after somebody chose Orla in its list."""
        for name in PASSWORDS:
            self.run(f"printf '[User]\\nSession=orla\\nSystemAccount=false\\n' > /var/lib/AccountsService/users/{name}")
            # The welcome would be over everything. Its own test takes this away.
            self.run(f"install -d -o {name} -g {name} /home/{name}/.config; "
                     f"kwriteconfig6 --file /home/{name}/.config/orlarc --group Desktop --key Welcomed true; "
                     f"chown {name}: /home/{name}/.config/orlarc")

    def turn_off(self):
        self.run("systemctl poweroff", check=False)
        wait_for(lambda: not self.is_running(), "the end", 60)

    # --- The session ---

    def open(self):
        """From the start of the computer to the desktop, through GDM."""
        self.wait_until_it_started()
        self.wait_for_list()
        self.enter()

    def wait_for_list(self):
        """Of the accounts, that GDM shows."""
        wait_for(lambda: "greeter" in self.run("loginctl --no-legend | awk '$4==\"seat0\"'"), "the login screen", 40, 0.5)
        time.sleep(5)

    def enter(self, place=0):
        """Of the list of GDM, the one at this place."""
        for _ in range(place):
            self.press("down")
        self.press("ret")
        time.sleep(1.5)
        self.type(PASSWORDS[self.name])
        self.press("ret")
        self.wait_for_shell()

    def wait_for_shell(self, timeout=40):
        wait_for(lambda: self.has("orla-shell"), f"the shell of {self.name}", timeout)
        # The bar and the dock at least, and the preparation of the windows.
        wait_for(lambda: len(self.surfaces()) >= 7, "the surfaces of the shell", timeout, 0.5)
        time.sleep(3)

    def has(self, program):
        return bool(self.run(f"pgrep -u {self.name} -f '^[^ ]*{program}'", check=False))

    def session(self, *names):
        """What logind knows about the session on the monitor."""
        said = self.run(f"loginctl show-session $(loginctl --no-legend | awk '$3==\"{self.name}\" && $4==\"seat0\"{{print $1; exit}}') "
                        + " ".join(f"-p {name}" for name in names))
        return dict(line.split("=", 1) for line in said.splitlines())

    def is_locked(self):
        return {"yes": True, "no": False}[self.session("LockedHint")["LockedHint"]]

    def lock(self):
        self.press("meta_l", "l")
        wait_for(self.is_locked, "the lock", 10)
        time.sleep(1.5)

    def answer(self, password=None):
        """Types a password where the keyboard is."""
        self.type(password or PASSWORDS[self.name])
        self.press("ret")
        time.sleep(3)

    def start(self, command, unit=None):
        """In the session, as another program there."""
        self.run(f"systemd-run --user -q --collect {f'--unit={unit}' if unit else ''} {command}", user=self.name)

    def open_from_menu(self, name):
        """As a person does it: the menu, the name, Enter."""
        self.press("meta_l", "k")
        time.sleep(1)
        self.type(name)
        time.sleep(0.8)
        self.press("ret")

    def write_note(self, name):
        """Opens a new text file of the person, by the window of Notes."""
        path = f"/home/{self.name}/Documentos/{name}"
        self.run(f"mkdir -p $(dirname {path}); : > {path}", user=self.name)
        self.start(f"/usr/bin/orla-notes {path}")
        self.wait_for_window(name)
        time.sleep(1)
        return path

    def evaluate(self, expression):
        """What an expression gives inside KWin."""
        mark = f"ORLA-{time.monotonic_ns()}"
        self.run(f"cat > /tmp/{mark}.js <<'END'\nprint('{mark} ' + JSON.stringify({expression}));\nEND\nchmod 644 /tmp/{mark}.js")
        scripting = "busctl --user call org.kde.KWin /Scripting org.kde.kwin.Scripting"
        self.run(f"{scripting} loadScript s /tmp/{mark}.js; {scripting} start; {scripting} unloadScript s /tmp/{mark}.js", user=self.name)

        def said():
            lines = self.run(f"journalctl -b --no-pager -o cat --grep '{mark} '", check=False).splitlines()
            return [line.split(f"{mark} ", 1)[1] for line in lines if f"{mark} " in line and "END" not in line]
        return json.loads(wait_for(said, f"an answer of KWin to {expression}", 10)[-1])

    def windows(self):
        return self.evaluate("workspace.windowList().filter(w => w.normalWindow && w.caption !== '').map(w => ({title: w.caption, app: w.resourceClass, "
                             "active: w.active, x: w.frameGeometry.x, y: w.frameGeometry.y, width: w.frameGeometry.width, "
                             "inside: {x: w.clientGeometry.x, y: w.clientGeometry.y, width: w.clientGeometry.width, height: w.clientGeometry.height}}))")

    def surfaces(self):
        try:
            return self.evaluate("workspace.windowList().filter(w => w.resourceClass == 'orla-shell').map(w => w.caption)")
        except AssertionError:
            return []

    def wait_for_window(self, title, timeout=15):
        return wait_for(lambda: [w for w in self.windows() if title in w["title"]], f"a window with {title}", timeout, 0.5)[0]

    def active_window(self):
        return self.evaluate("workspace.activeWindow ? workspace.activeWindow.caption : ''")

    # --- What is written in a window ---

    def items(self, program):
        """As a screen reader finds them."""
        self.send(ROOT / "tests/vm/reader.py", "/var/tmp/reader.py")
        self.run("busctl --user set-property org.a11y.Bus /org/a11y/bus org.a11y.Status IsEnabled b true", user=self.name)
        return json.loads(self.run(f"python3 /var/tmp/reader.py {program}", user=self.name))

    def find(self, program, name, role=""):
        """The ones with this name, or else those that have it among other words."""
        found = [item for item in self.items(program) if name in item["name"] and role in item["role"] and item["width"] > 0]
        return [item for item in found if item["name"] == name] or found

    def click_on(self, app, name, role="", timeout=15):
        """With the pointer, in the middle of what has this name in the window of an application of Orla."""
        program = app.rsplit(".", 1)[-1]
        deadline = time.monotonic() + timeout
        while True:
            window = [w for w in self.windows() if w["app"] == app][0]["inside"]
            found = [item for item in self.find(program, name, role) if item["y"] + item["height"] < window["height"]]
            if found:
                item = found[-1]
                break
            if time.monotonic() > deadline:
                raise AssertionError(f"Not within {timeout} s: {name} in {program}, among {[i['name'] for i in self.items(program)]}")
            # Further down in the page: what cannot be seen is not told.
            self.move(window["x"] + window["width"] * 0.6, window["y"] + window["height"] * 0.5)
            self.wheel(2)
            time.sleep(0.8)
        # The kernel ignores a pointer that is told to go where it already is.
        self.move(3, 3)
        time.sleep(0.1)
        self.click(window["x"] + item["x"] + item["width"] / 2, window["y"] + item["y"] + item["height"] / 2)
        time.sleep(1)

    def journal(self, *options):
        return self.run(f"journalctl -b --no-pager -o cat {' '.join(options)}", check=False)

    def picture(self, name):
        OUTPUT.mkdir(parents=True, exist_ok=True)
        return self.capture(OUTPUT / f"{name}.png")


if __name__ == "__main__":
    # To look at it by hand, with Orla installed: python3 tests/vm/person.py [DISK TO KEEP]
    seen = Person(disk=sys.argv[1] if len(sys.argv) > 1 else None, show=True, heard=True)
    print(f"pessoa: {PASSWORDS['pessoa']}\nvisita: {PASSWORDS['visita']}", flush=True)
    if len(sys.argv) > 1:
        print("On a disk that is kept, the ones that were chosen there are what counts.", flush=True)
    try:
        seen.process.wait()
    finally:
        seen.stop()
