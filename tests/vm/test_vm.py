"""What must not be tried in the computer of the person who develops: installing, the real login and the real lock, sleep, the
end, discs, networks and accounts (spec 0037). tests/vm/README.md tells how to make the machine.

    python3 tests/vm/test_vm.py [CLASS[.TEST]]

Each class has a machine of its own, so two or three of them can run at the same time.
"""

import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time
import unittest
import unittest.mock

from machine import DISK, ROOT, Monitor, wait_for
from person import APPLICATIONS, NAMES, PASSWORDS, Person, package

sys.path.insert(0, str(ROOT / "tests/support"))
from listener import Listener  # noqa: E402
from simulated_services import SimulatedServices  # noqa: E402

# What the hooks of pacman write again whenever a program comes or goes.
CACHES = ("mimeinfo.cache", "icon-theme.cache", "ld.so.cache", "/usr/share/mime/", "gschemas.compiled", "/etc/pacman.d/gnupg")


class MachineTest(unittest.TestCase):
    """One machine for all the tests of a class, in the order of their names."""

    options = {}

    @classmethod
    def setUpClass(cls):
        cls.person = Person(**cls.options)
        cls.addClassCleanup(cls.person.stop)
        cls.begin()

    @classmethod
    def begin(cls):
        cls.person.open()

    def run(self, result=None):
        """With a picture of what the person saw when it failed."""
        before = len(result.failures) + len(result.errors)
        super().run(result)
        if len(result.failures) + len(result.errors) > before and self.person.is_running():
            self.person.picture(f"failed-{self.id().rsplit('.', 1)[-1]}")
        return result

    def assertOpensNothing(self, person):
        """The shortcuts of the desktop, while it is locked."""
        before = person.windows()
        for keys in (("meta_l", "k"), ("meta_l", "q"), ("meta_l", "d"), ("alt", "tab"), ("alt", "f4"), ("ctrl", "alt", "t")):
            person.press(*keys)
        time.sleep(1)
        self.assertTrue(person.is_locked())
        self.assertEqual([w["title"] for w in person.windows()], [w["title"] for w in before])
        for _ in range(3):
            person.press("backspace")


class InstallTest(MachineTest):
    options = {"base": DISK}

    @classmethod
    def begin(cls):
        cls.person.wait_until_it_started()

    def files(self, *places):
        found = self.person.run(f"find {' '.join(places)} -xdev \\( -type f -o -type l \\) -printf '%p %s %l\\n'").splitlines()
        return {line for line in found if not any(cache in line for cache in CACHES)}

    def test_install_and_remove(self):
        person = self.person
        before = self.files("/usr", "/etc")
        said = person.install()
        self.assertIn("orla-desktop", person.run("pacman -Q orla-desktop"))
        self.assertNotIn("error", said.lower())
        self.assertNotIn("erro:", said.lower())
        self.assertEqual(before - self.files("/usr", "/etc"), set())  # Nothing of others changed.
        # The other sessions and the login are the ones of before.
        self.assertIn("gnome.desktop", person.run("ls /usr/share/wayland-sessions"))
        self.assertEqual(person.run("systemctl is-enabled gdm").strip(), "enabled")
        person.choose_orla()
        person.run("systemctl restart accounts-daemon gdm")
        person.wait_for_list()
        person.enter()
        note = person.write_note("maré.txt")
        person.type("Uma nota da pessoa")
        person.press("ctrl", "s")
        time.sleep(2)
        self.assertEqual(person.run(f"cat {note}").strip(), "Uma nota da pessoa")
        # Another version comes while the session is open: what runs goes on, and what opens afterwards is the new one.
        shell = person.run("pgrep -u pessoa -x orla-shell")
        person.install()
        person.open_from_menu("Calculadora")
        person.wait_for_window("Calculadora")
        self.assertEqual(person.run("pgrep -u pessoa -x orla-shell"), shell)
        self.assertTrue([window for window in person.windows() if "maré.txt" in window["title"]])
        person.run("loginctl terminate-user pessoa", check=False)
        time.sleep(4)
        own = self.files("/home/pessoa")
        person.run("pacman -R --noconfirm orla-desktop")
        self.assertEqual(self.files("/usr", "/etc"), before)
        self.assertEqual(self.files("/home/pessoa"), own)
        # And the computer goes on with GNOME.
        person.run("printf '[User]\\nSession=gnome\\n' > /var/lib/AccountsService/users/pessoa; systemctl restart accounts-daemon gdm")
        person.wait_for_list()
        person.press("ret")
        time.sleep(1.5)
        person.answer()
        wait_for(lambda: person.has("gnome-shell"), "GNOME", 30)


def guide(title):
    """The commands of one part of docs/instalar.md."""
    part = (ROOT / "docs/instalar.md").read_text().split(f"\n## {title}\n", 1)[1].split("\n## ", 1)[0]
    return [(kind, re.sub(r"^   ", "", text, flags=re.MULTILINE)) for kind, text in re.findall(r"```(bash|ini)\n(.*?)\s*```", part, re.DOTALL)]


def prepare_pacman(person):
    """As an installed system has it: a mirror, here the official one that serves everybody, and the keys of the system."""
    person.run("echo 'Server = https://geo.mirror.pkgbuild.com/$repo/os/$arch' > /etc/pacman.d/mirrorlist")
    person.run("pacman-key --init && pacman-key --populate", timeout=120)


class RepositoryTest(MachineTest):
    """Spec 0041: what docs/instalar.md tells people to do, with a repository and a key that are only of this test."""

    options = {"base": DISK}
    address = "http://127.0.0.1:8080"

    @classmethod
    def begin(cls):
        cls.person.wait_until_it_started()
        folder = tempfile.TemporaryDirectory(prefix="orla-repository-", dir="/tmp")
        cls.addClassCleanup(folder.cleanup)
        cls.folder = Path(folder.name)
        # The key as packages/signing_key.sh makes it, and in "keys" only the part that goes to GitHub.
        password = "only for this test"
        cls.keys = cls.folder / "keys"
        cls.keys.mkdir(mode=0o700)
        cls.addClassCleanup(subprocess.run, ["gpgconf", "--homedir", cls.keys, "--kill", "all"])
        script, environment = ROOT / "packages/signing_key.sh", {**os.environ, "ORLA_KEY_MAIL": "orla@example.invalid"}
        subprocess.run([script, "new", cls.folder / "whole"], check=True, capture_output=True, text=True, input=f"{password}\n" * 2, env=environment)
        cls.key = subprocess.run([script, "use"], check=True, capture_output=True, text=True,
                                 env={**environment, "CI": "true", "GNUPGHOME": str(cls.keys), "ORLA_SIGNING_PASSPHRASE": password,
                                      "ORLA_SIGNING_KEY": (cls.folder / "whole/github-secret.asc").read_text()}).stdout.strip()
        prepare_pacman(cls.person)

    def sign(self, *packages):
        return subprocess.run(["env", f"GNUPGHOME={self.keys}", ROOT / "packages/repository.sh", self.key, self.folder / "served", *packages],
                              capture_output=True, text=True)

    def publish(self, *packages):
        done = self.sign(*packages)
        self.assertEqual(done.returncode, 0, done.stderr)
        self.assertIn(self.key, done.stdout)
        subprocess.run(["tar", "-C", self.folder / "served", "-cf", self.folder / "served.tar", "."], check=True)
        self.person.send(self.folder / "served.tar", "/root/served.tar")
        self.person.run("rm -rf /srv/orla; mkdir -p /srv/orla; tar -C /srv/orla --no-same-owner -xf /root/served.tar")

    def another_release(self, number, place="/home/builder/work"):
        """The same package, as if it were built again, in that place."""
        folder = self.folder / f"release-{number}"
        folder.mkdir()
        subprocess.run(["bsdtar", "-xf", package(), "-C", folder], check=True)
        information = folder / ".PKGINFO"
        version = re.search(r"^pkgver = (.*)-\d+$", information.read_text(), re.MULTILINE)[1]
        information.write_text(re.sub(r"^pkgver = .*$", f"pkgver = {version}-{number}", information.read_text(), flags=re.MULTILINE))
        built = folder / ".BUILDINFO"
        built.write_text(re.sub(r"^builddir = .*$", f"builddir = {place}", built.read_text(), flags=re.MULTILINE))
        (folder / ".MTREE").unlink()
        new = self.folder / f"orla-desktop-{version}-{number}-x86_64.pkg.tar.zst"
        names = [".PKGINFO", *sorted(part.name for part in folder.iterdir() if part.name != ".PKGINFO")]
        subprocess.run(["bsdtar", "--uid", "0", "--gid", "0", "--uname", "root", "--gname", "root", "--zstd", "-cf", new, *names], cwd=folder, check=True)
        return new

    def guide(self, title):
        """With the address and the key of this test."""
        return [(kind, re.sub(r"\b[0-9A-F]{40}\b", self.key, re.sub(r"https://github\.com/[^/]+/orla-desktop/releases/download", self.address, text)))
                for kind, text in guide(title)]

    def version(self):
        return self.person.run("pacman -Q orla-desktop").split()[1]

    def test_what_is_not_signed(self):
        """A package of this computer alone, and one that would take the place of what people have already."""
        self.publish(package())
        before = {path: path.read_bytes() for path in (self.folder / "served").rglob("*") if path.is_file()}
        same = self.another_release(int(package().name.rsplit("-", 2)[1]))
        for refused, why in ((self.another_release(8, "/home/somebody/orla"), "--clean"), (same, "ORLA_RELEASE")):
            done = self.sign(refused)
            self.assertEqual(done.returncode, 1)
            self.assertIn(why, done.stderr)
        self.assertEqual({path: path.read_bytes() for path in (self.folder / "served").rglob("*") if path.is_file()}, before)

    def test_as_the_guide_tells(self):
        person = self.person
        self.publish(package())
        person.run("systemd-run --unit=served python3 -m http.server --bind 127.0.0.1 --directory /srv/orla 8080")
        wait_for(lambda: person.run(f"curl -fsI {self.address}/x86_64/orla.asc", check=False), "the server of the repository")
        first = package().name.split("-x86_64")[0].removeprefix("orla-desktop-")
        # The update of the whole system is not what is proved here.
        steps = [(kind, text.replace("-Syu orla-desktop", "-Sy --noconfirm orla-desktop")) for kind, text in self.guide("Instalar")]
        self.assertEqual([kind for kind, _ in steps], ["bash", "bash", "ini", "bash"])
        look, trust, place, install = (text for _, text in steps)
        person.run(f"cat >> /etc/pacman.conf <<'END'\n\n{place}\nEND")

        # Before the key is accepted, nothing of the repository is.
        said = person.run(f"LC_ALL=C {install} 2>&1", check=False)
        self.assertIn("PGP", said)
        self.assertEqual(person.run("pacman -Q orla-desktop 2>/dev/null", check=False), "")

        self.assertIn(self.key, person.run(f"cd /root; {look}").replace(" ", ""))
        person.run(f"cd /root; {trust}")
        person.run(install, timeout=180)
        self.assertEqual(self.version(), first)
        self.assertIn("orla.desktop", person.run("ls /usr/share/wayland-sessions"))
        person.choose_orla()
        person.run("systemctl restart accounts-daemon gdm")
        person.wait_for_list()
        person.enter()

        # A new release comes with the updates, and the one of before is still there.
        second = self.another_release(2)
        self.publish(second)
        person.run(install, timeout=180)
        self.assertEqual(self.version(), first.rsplit("-", 1)[0] + "-2")
        [(_, back)] = self.guide("Voltar à versão anterior")
        person.run(back.replace("VERSAO", first).replace("-U ", "-U --noconfirm "), timeout=180)
        self.assertEqual(self.version(), first)

        # What somebody changed on the server is refused.
        self.publish(self.another_release(3))
        person.run("printf x | dd of=$(ls /srv/orla/x86_64/*-3-x86_64.pkg.tar.zst) bs=1 seek=5000 conv=notrunc 2>/dev/null")
        said = person.run(f"LC_ALL=C {install} 2>&1", check=False)
        self.assertRegex(said, "invalid or corrupted package|signature")
        self.assertEqual(self.version(), first)

        [(_, remove)] = self.guide("Remover")
        person.run(remove.replace("-R ", "-R --noconfirm "))
        self.assertNotIn("orla.desktop", person.run("ls /usr/share/wayland-sessions"))


@unittest.skipUnless(os.environ.get("ORLA_PUBLISHED"), "looks at what is published: ORLA_PUBLISHED=1")
class PublishedTest(MachineTest):
    """Spec 0042: what somebody gets today who follows the guide, from the real address and with the real key."""

    options = {"base": DISK}

    @classmethod
    def begin(cls):
        cls.person.wait_until_it_started()
        prepare_pacman(cls.person)

    def test_as_the_guide_tells(self):
        person = self.person
        look, trust, place, install = (text for _, text in guide("Instalar"))
        said = " ".join(person.run(f"cd /root; {look}").split())
        text = " ".join((ROOT / "docs/instalar.md").read_text().split())
        shown = re.search(r"((?:[0-9A-F]{4} ){9}[0-9A-F]{4})", said)[1]
        self.assertIn(f"`{shown}`", text)
        self.assertIn(shown.replace(" ", ""), trust)
        person.run(f"cd /root; {trust}")
        person.run(f"cat >> /etc/pacman.conf <<'END'\n\n{place}\nEND")
        person.run(install.replace("-Syu", "-Syu --noconfirm"), timeout=900)
        print(person.run("pacman -Q orla-desktop kwin"), end="")
        version = re.search(r"^pkgver=(.*)$", (ROOT / "packages/orla-desktop/PKGBUILD").read_text(), re.MULTILINE)[1]
        self.assertTrue(person.run("pacman -Q orla-desktop").startswith(f"orla-desktop {version}-"))
        self.assertEqual(person.run("/usr/lib/orla/orla-fit"), "")
        # Whoever has the first version that was published gets this one with the system.
        [(_, back)] = guide("Voltar à versão anterior")
        person.run(back.replace("VERSAO", "0.1.0-1").replace("-U ", "-U --noconfirm "), timeout=300)
        self.assertEqual(person.run("pacman -Q orla-desktop"), "orla-desktop 0.1.0-1\n")
        person.run("pacman -Syu --noconfirm", timeout=300)
        self.assertTrue(person.run("pacman -Q orla-desktop").startswith(f"orla-desktop {version}-"))
        self.assertEqual(person.run("/usr/lib/orla/orla-fit"), "")
        # From here on, as somebody who comes back to the login.
        person.choose_orla()
        person.run("systemctl restart accounts-daemon gdm")
        person.wait_for_list()
        person.enter()
        person.open_from_menu("Calculadora")
        person.wait_for_window("Calculadora")
        person.picture("published")
        [(_, remove)] = guide("Remover")
        person.run(remove.replace("-R ", "-R --noconfirm "))
        self.assertNotIn("orla.desktop", person.run("ls /usr/share/wayland-sessions"))


class SessionTest(MachineTest):
    def test_1_session(self):
        person = self.person
        self.assertEqual(person.session("Type", "Class"), {"Type": "wayland", "Class": "user"})
        self.assertIn("XDG_CURRENT_DESKTOP=Orla\n", person.run("systemctl --user show-environment", user="pessoa"))
        self.assertEqual(person.run("systemctl --user --failed --no-legend", user="pessoa"), "")
        person.picture("desktop")

    def test_2_applications(self):
        """From the menu, by their names, as a person opens them."""
        person = self.person
        for name, title in zip(APPLICATIONS, NAMES, strict=True):
            with self.subTest(application=name):
                person.open_from_menu(title)
                wait_for(lambda name=name: f"org.orla.{name}" in [w["app"] for w in person.windows()], title, 15, 0.5)
        person.picture("applications")
        scopes = person.run("systemctl --user --no-legend --no-pager list-units 'app-orla-*'", user="pessoa")
        for name in APPLICATIONS:
            self.assertIn(f"app-orla-org.orla.{name}", scopes)
        self.assertNotIn("orla", person.run("coredumpctl list --no-pager 2>&1", check=False))
        self.assertEqual(person.journal("-p err", "_UID=1000", "| grep -i orla"), "")

    def test_3_frame_follows_the_person(self):
        """KWin has a place of its own for its preferences, and the frame is drawn there."""
        person = self.person
        settings = person.wait_for_window("Configurações")
        spot = round(settings["x"]) + 500, round(settings["y"]) + 20
        for theme, is_right in (("dark", lambda color: max(color) < 90), ("light", lambda color: min(color) > 150)):
            person.run(f"kwriteconfig6 --notify --file orlarc --group Appearance --key Theme {theme}", user="pessoa")
            person.press("alt", "tab")
            time.sleep(1.5)
            window = person.wait_for_window("Configurações")
            spot = round(window["x"]) + 500, round(window["y"]) + 20
            person.start("/usr/bin/orla-settings")  # In front of the others.
            time.sleep(1.5)
            self.assertTrue(is_right(person.picture(f"frame-{theme}").pixel(*spot)), theme)

    def test_4_copied_text_stays(self):
        """After the program where it was is closed."""
        person = self.person
        person.write_note("origem.txt")
        person.type("concha azul")
        person.press("ctrl", "a")
        person.press("ctrl", "c")
        person.press("ctrl", "s")
        time.sleep(1)
        person.evaluate("workspace.windowList().filter(w => w.resourceClass == 'org.orla.Notes').map(w => w.closeWindow())")
        wait_for(lambda: not person.has("orla-notes"), "the end of Notes", 10)
        note = person.write_note("destino.txt")
        person.press("ctrl", "v")
        person.press("ctrl", "s")
        time.sleep(1.5)
        self.assertEqual(person.run(f"cat {note}").strip(), "concha azul")

    def test_5_second_monitor(self):
        """Plugged and taken out, with a window in use."""
        person = self.person
        active = person.active_window()
        person.capture()
        second = Monitor(person.folder / "monitor-1")
        second.resize(1280, 800)
        wait_for(lambda: person.evaluate("workspace.screens.length") == 2, "the second monitor", 15, 0.5)
        time.sleep(3)
        self.assertEqual(person.active_window(), active)
        picture = second.picture()
        self.assertEqual((picture.width, picture.height), (1280, 800))
        self.assertGreater(len({picture.pixel(x, 400) for x in range(0, 1280, 40)}), 5)  # It has the wallpaper.
        self.assertTrue(person.has("orla-shell"))

    def test_6_leave(self):
        self.enter_again()

    def test_7_opens_with_the_session(self):
        """Once, also what an older version of Orla stored, that systemd opens too. The first session corrects it."""
        person = self.person
        entry = "[Desktop Entry]\nType=Application\nName=Contador\nExec=sh -c 'echo x >> /home/pessoa/{0}; sleep 600'\n"
        for folder, name, more in ((".local/share/applications", "contador", ""),
                                   (".config/autostart", "orla-contador", "OnlyShowIn=Orla;\nX-Orla-Application=contador.desktop\n"),
                                   (".config/autostart", "outro", "")):
            text = entry.format("outro" if name == "outro" else "contador") + more
            person.run(f"mkdir -p ~/{folder}; cat > ~/{folder}/{name}.desktop << 'END'\n{text}END", user="pessoa")
        self.enter_again()
        self.assertIn("X-systemd-skip=true", person.run("cat /home/pessoa/.config/autostart/orla-contador.desktop"))
        person.run("rm /home/pessoa/contador /home/pessoa/outro")
        self.enter_again()
        time.sleep(3)
        self.assertEqual(person.run("cat /home/pessoa/contador /home/pessoa/outro"), "x\nx\n")

    def enter_again(self):
        person = self.person
        person.run("systemctl --user stop orla-session.target; loginctl terminate-user pessoa", check=False)
        wait_for(lambda: not person.has("kwin_wayland"), "the end of the session", 20)
        person.wait_for_list()
        person.enter()


class WelcomeTest(MachineTest):
    """Spec 0040: the first session of an account, from the login screen."""

    @classmethod
    def begin(cls):
        cls.person.wait_until_it_started()
        cls.person.run("rm /home/pessoa/.config/orlarc")
        cls.person.wait_for_list()
        cls.person.enter()

    def test_first_session(self):
        person = self.person

        def covered():
            return "9" in person.evaluate("workspace.windowList().filter(w => w.resourceClass == 'orla-shell').map(w => String(w.layer))")
        self.assertTrue(covered())
        person.picture("welcome")
        for _ in range(9):  # With the step of the sounds: the machine has a card, that nobody hears.
            person.press("ret")
            time.sleep(1.5)
        wait_for(lambda: not covered(), "the desktop", 10)
        self.assertIn("Welcomed=true", person.run("cat /home/pessoa/.config/orlarc"))
        person.picture("welcome-after")


class LockTest(MachineTest):
    def test_1_password(self):
        person = self.person
        type(self).note = person.write_note("nota.txt")
        title = person.active_window()
        self.assertIn("nota.txt", title)
        person.lock()
        person.picture("lock")
        self.assertOpensNothing(person)
        person.answer("errada")
        self.assertTrue(person.is_locked())
        person.answer()
        self.assertFalse(person.is_locked())
        self.assertEqual(person.active_window(), title)
        self.assertNotIn(PASSWORDS["pessoa"], person.journal())

    def test_1_what_was_copied(self):
        """It does not come into the lock, where the eye would show it, and it is there again afterwards."""
        person = self.person
        note = person.write_note("segredo.txt")
        person.type("concha azul")
        person.press("ctrl", "a")
        person.press("ctrl", "c")
        person.lock()
        person.press("ctrl", "v")
        person.press("shift", "insert")
        time.sleep(0.5)
        person.picture("lock-paste")
        person.answer()  # With something before it, this would be another password.
        self.assertFalse(person.is_locked())
        person.press("ctrl", "a")
        person.press("ctrl", "v")
        person.press("ctrl", "v")
        person.press("ctrl", "s")
        time.sleep(1.5)
        self.assertEqual(person.run(f"cat {note}").strip(), "concha azul" * 2)
        person.evaluate("[workspace.activeWindow].map(w => w.closeWindow())")
        time.sleep(1)

    def test_2_over_the_overview(self):
        person = self.person
        person.press("meta_l", "q")
        time.sleep(1.5)
        person.lock()
        self.assertOpensNothing(person)
        person.answer()
        self.assertFalse(person.is_locked())

    def test_3_locker_that_fails(self):
        """Who ends the program that draws the lock does not get in."""
        person = self.person
        person.lock()
        person.run("pkill -KILL -u pessoa kscreenlocker_g")
        time.sleep(2)
        self.assertTrue(person.is_locked())
        self.assertOpensNothing(person)
        person.answer()
        self.assertFalse(person.is_locked())

    def test_3_menu_of_the_gear(self):
        """Spec 0043: in a real session it has everything, from the lock to turning off."""
        person = self.person
        person.click(1410, 25)
        time.sleep(1)
        person.picture("session-menu")
        person.click(1320, 49 + 6 + 16)
        wait_for(person.is_locked, "the lock", 10)
        time.sleep(1.5)
        person.answer()
        self.assertFalse(person.is_locked())

    def test_4_another_account(self):
        """Both sessions stay open, and the keyboard goes back to the window in use."""
        person = self.person
        title = person.active_window()
        person.run("gdbus call --system -d org.gnome.DisplayManager -o /org/gnome/DisplayManager/LocalDisplayFactory "
                   "-m org.gnome.DisplayManager.LocalDisplayFactory.CreateTransientDisplay", user="pessoa")
        time.sleep(7)
        person.name = "visita"
        try:
            person.enter(place=1)
            self.assertEqual(person.session("Active"), {"Active": "yes"})
        finally:
            person.name = "pessoa"
        person.run("loginctl activate $(loginctl --no-legend | awk '$3==\"pessoa\" && $4==\"seat0\"{print $1; exit}')")
        time.sleep(3)
        self.assertEqual(person.active_window(), title)
        person.type("de volta")
        person.press("ctrl", "s")
        time.sleep(2)
        self.assertEqual(person.run(f"cat {self.note}").strip(), "de volta")


class SoundTest(MachineTest):
    """Spec 0045, with a sound server that only exists for the test in the place of the speakers of this computer."""

    options = {"heard": True}

    @classmethod
    def setUpClass(cls):
        cls.services = SimulatedServices()
        cls.addClassCleanup(cls.services.close)
        cls.enterClassContext(unittest.mock.patch.dict(os.environ, cls.services.environment))
        super().setUpClass()

    @classmethod
    def begin(cls):
        cls.listener = Listener(os.environ)
        super().begin()
        time.sleep(4)

    def heard(self):
        time.sleep(1.5)
        names = self.listener.stop()
        type(self).listener = Listener(os.environ)
        time.sleep(0.5)
        return names

    def test_sounds_of_a_session(self):
        person = self.person
        # Who enters, and nothing about the windows that are already there.
        self.assertEqual(self.heard(), ["enter"])
        person.write_note("nota.txt")
        self.assertEqual(self.heard(), ["open"])
        person.lock()
        person.answer("errada")
        self.assertEqual(self.heard(), ["refused"])
        person.answer()
        self.assertEqual(self.heard(), ["enter"])
        self.listener.stop()


class SleepTest(MachineTest):
    # The accelerated card forgets its pictures when the machine sleeps.
    options = {"card": "VGA"}

    def test_sleep_and_end(self):
        person = self.person
        self.assertFalse(person.is_locked())
        person.run("(sleep 1; systemctl suspend) > /dev/null 2>&1 &")
        wait_for(lambda: person.state() == "suspended", "the sleep", 30)
        time.sleep(2)
        person.ask("system_wakeup")
        wait_for(lambda: person.state() == "running", "the return", 20)
        wait_for(person.answers, "the system", 30)
        self.assertTrue(person.is_locked())
        # It was locked before it slept, and not after.
        said = person.run("journalctl -b --no-pager -o cat | grep -n 'org.kde.screensaver\\|PM: suspend entry\\|kscreenlocker_greet' | head -5", check=False)
        self.assertIn("suspend entry", said)
        person.press("shift")
        time.sleep(2)
        person.picture("after-the-sleep")
        person.answer()
        self.assertFalse(person.is_locked())


class EndTest(MachineTest):
    def test_1_restart(self):
        person = self.person
        before = person.run("cat /proc/sys/kernel/random/boot_id")
        person.run("busctl call org.freedesktop.login1 /org/freedesktop/login1 org.freedesktop.login1.Manager Reboot b false")
        time.sleep(5)
        person.wait_until_it_started()
        self.assertNotEqual(person.run("cat /proc/sys/kernel/random/boot_id"), before)
        person.open()

    def test_2_power_button(self):
        """It asks. Then the person confirms with the keyboard."""
        person = self.person
        person.ask("system_powerdown")
        time.sleep(2.5)
        self.assertTrue(person.is_running())
        person.picture("power-button")
        person.press("esc")
        time.sleep(1)
        person.ask("system_powerdown")
        time.sleep(2.5)
        person.press("ret")
        wait_for(lambda: not person.is_running(), "the end", 60)


class LoginTest(MachineTest):
    """The login screen of Orla, in the place of GDM (spec 0024), as modelos/LEIA.md tells, and the way back."""

    @classmethod
    def begin(cls):
        person = cls.person
        person.wait_until_it_started()
        person.send(ROOT / "modelos/greetd.toml", "/etc/greetd/config.toml")
        person.send(ROOT / "modelos/orla-login.conf", "/etc/tmpfiles.d/orla-login.conf")
        person.run("systemd-tmpfiles --create orla-login.conf; systemctl disable gdm; systemctl enable greetd; systemctl stop gdm; systemctl start greetd")

    def wait_for_login(self):
        wait_for(lambda: self.person.run("pgrep -u greeter -f orla-login", check=False), "the login screen of Orla", 40)
        time.sleep(5)

    def test_1_enters(self):
        person = self.person
        self.wait_for_login()
        person.picture("login")
        person.answer("errada")
        self.assertFalse(person.has("orla-shell"))
        time.sleep(2)
        person.answer()
        person.wait_for_shell()
        self.assertEqual(person.session("Type", "Desktop"), {"Type": "wayland", "Desktop": "orla"})
        self.assertNotIn(PASSWORDS["pessoa"], person.journal())

    def test_2_the_other_and_who_was_last(self):
        person = self.person
        person.run("loginctl terminate-user pessoa", check=False)
        self.wait_for_login()
        self.assertEqual(person.run("stat -c '%a %U' /var/lib/orla-login").strip(), "700 greeter")
        self.assertIn("pessoa", person.run("cat /var/lib/orla-login/.local/state/orla-login"))
        person.answer()
        person.wait_for_shell()

    def test_3_way_back(self):
        person = self.person
        person.run("systemctl disable greetd; systemctl enable gdm; systemctl stop greetd; systemctl start gdm")
        person.wait_for_list()
        person.enter()


class DiscTest(MachineTest):
    options = {"options": ()}

    def plug(self, name):
        image = self.person.folder / f"{name}.img"
        with open(image, "wb") as file:
            file.truncate(64 << 20)
        subprocess.run(["mkfs.fat", "-n", name.upper(), str(image)], check=True, stdout=subprocess.DEVNULL)
        self.person.ask("blockdev-add", **{"node-name": name, "driver": "raw", "file": {"driver": "file", "filename": str(image)}})
        self.person.ask("device_add", driver="usb-storage", id=f"{name}-stick", drive=name, bus="usb.0", removable=True, serial=name)

    def place_of(self, name):
        return self.person.run(f"findmnt -rno TARGET -S LABEL={name.upper()}", check=False).strip()

    def test_stick(self):
        person = self.person
        self.plug("concha")
        wait_for(lambda: "CONCHA" in person.run("lsblk -no LABEL", check=False), "the stick", 20)
        time.sleep(2)
        self.assertEqual(self.place_of("concha"), "")  # Nobody asked to read it yet.
        person.start("/usr/bin/orla-files")
        person.wait_for_window("Arquivos")
        person.click_on("org.orla.Files", "CONCHA")
        place = wait_for(lambda: self.place_of("concha"), "the open stick", 15)
        self.assertTrue(place.startswith("/run/media/pessoa/"), place)
        person.wait_for_window("CONCHA")
        person.picture("stick")
        person.run(f"echo areia > '{place}/nota.txt'", user="pessoa")
        # Pulled out without a word: the notice, and the window goes home.
        person.ask("device_del", id="concha-stick")
        person.wait_for_window("Arquivos")
        person.picture("stick-pulled-out")
        self.assertTrue(person.has("orla-files"))
        self.assertEqual(person.run("coredumpctl list --no-pager 2>&1 | grep -c orla; true").strip(), "0")


class NetworkTest(MachineTest):
    NAME = "Praia de Teste"

    def state(self):
        return self.person.run("nmcli -t -f DEVICE,STATE,CONNECTION dev | grep ^wlan0", check=False).strip()

    def test_wifi(self):
        """An access point of the machine itself, over two radios that the kernel makes up."""
        person = self.person
        person.run(f"""modprobe mac80211_hwsim radios=2; sleep 1
printf 'interface=wlan1\\nssid={self.NAME}\\nhw_mode=g\\nchannel=6\\nwpa=2\\nwpa_key_mgmt=WPA-PSK\\nrsn_pairwise=CCMP\\nwpa_passphrase=areia-molhada\\n' > /root/ap.conf
nmcli dev set wlan1 managed no; sleep 1; ip link set wlan1 up; ip addr add 10.77.0.1/24 dev wlan1
systemd-run -q --unit=ap -p Restart=on-failure -p RestartSec=1 hostapd /root/ap.conf
systemd-run -q --unit=lease dnsmasq -k -p 0 -i wlan1 --bind-interfaces -F 10.77.0.10,10.77.0.50""")
        wait_for(lambda: self.NAME in person.run("nmcli -t -f SSID dev wifi list ifname wlan0 --rescan yes", check=False), "the network", 40, 2)
        person.start("/usr/bin/orla-settings net")
        person.wait_for_window("Configurações")
        wait_for(lambda: person.find("Settings", self.NAME), "the network in the list", 30, 1)
        person.click_on("org.orla.Settings", "Conectar", "button")
        person.type("areia-seca")
        person.press("ret")
        wait_for(lambda: person.find("orla-shell", "senha não funcionou"), "words about the password", 60, 1)
        person.picture("wifi-wrong-password")
        self.assertNotIn(":connected:", self.state())
        person.press("ctrl", "a")
        person.type("areia-molhada")
        person.press("ret")
        wait_for(lambda: f":connected:{self.NAME}" in self.state(), "the network", 40, 1)
        time.sleep(1.5)
        person.picture("wifi")
        # The one that failed left nothing behind, and nobody else reads the password.
        self.assertEqual(person.run("nmcli -t -f NAME,TYPE con | grep -c wireless").strip(), "1")
        self.assertEqual(set(person.run("stat -c %a /etc/NetworkManager/system-connections/*").split()), {"600"})
        for password in ("areia-seca", "areia-molhada"):
            self.assertNotIn(password, person.journal())
        # It goes away and comes back by itself.
        person.run("systemctl stop ap")
        wait_for(lambda: ":connected:" not in self.state(), "the end of the network", 30, 1)
        person.run("systemd-run -q --unit=ap -p Restart=on-failure -p RestartSec=1 hostapd /root/ap.conf")
        wait_for(lambda: f":connected:{self.NAME}" in self.state(), "the network again", 60, 1)


class AccountTest(MachineTest):
    NEW = "nova-senha-7"

    def kept(self, name="pessoa"):
        return self.person.run(f"getent shadow {name} | cut -d: -f2", check=False).strip()

    def fill(self, *passwords):
        for password in passwords:
            self.person.type(password)
            self.person.press("ret")
            time.sleep(1)
        time.sleep(4)

    def test_1_own_password(self):
        person = self.person
        before = self.kept()
        person.start("/usr/bin/orla-settings user")
        person.wait_for_window("Configurações")
        person.click_on("org.orla.Settings", "Trocar", "button")
        self.fill("errada", self.NEW, self.NEW)
        person.picture("password-wrong")
        self.assertEqual(self.kept(), before)
        person.press("esc")
        time.sleep(1)
        person.click_on("org.orla.Settings", "Trocar", "button")
        self.fill(PASSWORDS["pessoa"], self.NEW, self.NEW)
        self.assertNotEqual(self.kept(), before)
        self.assertNotIn(self.NEW, person.journal())
        person.lock()
        person.answer()
        self.assertTrue(person.is_locked())
        person.answer(self.NEW)
        self.assertFalse(person.is_locked())

    def test_2_new_account(self):
        """The system asks for the password of an administrator, in the window of Orla."""
        person = self.person
        person.click_on("org.orla.Settings", "Adicionar", "button")
        self.fill("Maria da Praia", "concha-azul-9", "concha-azul-9")
        person.picture("new-account")
        self.assertEqual(self.kept("maria"), "")
        person.answer("errada")
        self.assertEqual(self.kept("maria"), "")
        person.answer(self.NEW)
        wait_for(lambda: self.kept("maria").startswith("$"), "the account", 15)
        self.assertNotIn("wheel", person.run("id maria"))
        self.assertNotIn("concha-azul-9", person.journal())


class ProgramsTest(MachineTest):
    def test_firefox_saves_with_the_window_of_orla(self):
        person = self.person
        person.run("echo '<!doctype html><title>Praia</title><h1>Praia</h1>' > /home/pessoa/pagina.html; chown pessoa: /home/pessoa/pagina.html")
        person.open_from_menu("Firefox")
        person.wait_for_window("Firefox", 30)
        time.sleep(5)
        person.press("ctrl", "l")
        person.type("file:///home/pessoa/pagina.html\n")
        time.sleep(3)
        person.press("ctrl", "s")
        # Orla says who asks: the system knows it by its own group, and not by what the program says.
        person.wait_for_window("Firefox: ", 20)
        time.sleep(1)
        person.picture("firefox-saves")
        person.press("ret")
        wait_for(lambda: person.run("ls /home/pessoa/Downloads", check=False).strip(), "the saved page", 15)


if __name__ == "__main__":
    sys.argv[1:] = sys.argv[1:] or ["-v"]
    unittest.main()
