#!/usr/bin/env python3
"""Spec 0023, R6: a link or a file of an application that cannot open it itself."""

import subprocess
import time
import unittest

from gi.repository import Gio, GLib

from portal_client import ACCEPTED, CANCELLED, DESKTOP, PORTAL
from portal_scene import PortalScene
from sandbox import SandboxedApp

SANDBOXED = "org.example.Reader"
# Of a kind that no program of this computer opens.
ADDRESS = "orla-test://pessoa:segredo@exemplo.test/pagina?a=1"
OPENS = "x-scheme-handler/orla-test;application/x-orla-test;"


class OpenWithTest(unittest.TestCase):
    def setUp(self):
        self.scene = PortalScene({"AppChooser": "orla"}, backends=[])
        self.addCleanup(self.scene.close)
        home = self.scene.session.home
        self.opened = {name: home / f"opened-{name}" for name in ("first", "second")}
        script = home / "opener.sh"
        script.write_text('#!/bin/sh\nprintf "%s\\n%s\\n" "$2" "${XDG_ACTIVATION_TOKEN:+token}" > "$1.new"\nmv "$1.new" "$1"\n')
        script.chmod(0o755)
        for name, file in self.opened.items():
            # One of them twice, as some programs do.
            self.scene.install_entry(f"org.example.{name}.hidden", f"Navegador {name}", f"{script} {file} %u",
                                     MimeType=OPENS, Icon="firefox", NoDisplay="true")
            self.scene.install_entry(f"org.example.{name}", f"Navegador {name}", f"{script} {file} %u",
                                     MimeType=OPENS, Icon="firefox", StartupNotify="true")
        self.scene.install_entry(SANDBOXED, "Leitor")
        packages = self.scene.session.config.parent / "data/mime/packages"
        packages.mkdir(parents=True)
        (packages / "orla-test.xml").write_text(
            '<?xml version="1.0"?><mime-info xmlns="http://www.freedesktop.org/standards/shared-mime-info">'
            '<mime-type type="application/x-orla-test"><glob pattern="*.orla-test"/></mime-type></mime-info>')
        subprocess.run(["update-mime-database", str(packages.parent)], check=True, timeout=20)
        # Our program only starts now, as in a session that finds them installed. The service already knows it.
        self.scene.services.start_backend("orla")
        self.scene.services.stop("frontend")
        self.scene.services.start_frontend()

    def ask(self):
        application = SandboxedApp(self.scene, SANDBOXED, "link", ADDRESS)
        self.addCleanup(application.close)
        self.scene.dialog()
        return application

    def written(self, name):
        file = self.opened[name]
        self.scene.until(file.exists, f"the {name} program")
        return file.read_text().splitlines()

    def test_the_chosen_application_opens_the_link(self):
        application = self.ask()
        self.scene.capture().save(str(self.scene.output("open-with")))
        # The second one of two. Nothing is chosen yet, so the button that opens is not there for the keyboard.
        for key in ("tab", "tab", "space", "tab", "tab", "enter"):
            self.scene.keyboard.press(key)
        self.assertEqual(application.report(), {"code": ACCEPTED})
        self.scene.until(lambda: any(file.exists() for file in self.opened.values()), "any of the two")
        time.sleep(0.5)
        self.assertEqual([file.exists() for file in self.opened.values()].count(True), 1)
        name = next(name for name, file in self.opened.items() if file.exists())
        # With what lets its window come to the front.
        self.assertEqual(self.written(name), [ADDRESS, "token"])
        self.assertEqual(self.scene.complaints(), [])

    def test_nothing_opens_when_the_person_gives_up(self):
        application = self.ask()
        self.scene.keyboard.press("escape")
        self.assertEqual(application.report(), {"code": CANCELLED})
        application = self.ask()
        self.scene.keyboard.press("enter")
        self.assertEqual(application.report(), {"code": CANCELLED})
        time.sleep(0.5)
        self.assertFalse(any(file.exists() for file in self.opened.values()))

    def test_a_file_opens_too(self):
        """Without a way to it for the application that asks: it only has the open file."""
        file = self.scene.files / "carta.orla-test"
        file.write_text("Uma carta.")
        client = self.scene.client
        descriptors = Gio.UnixFDList.new()
        with open(file, "rb") as opened:
            index = descriptors.append(opened.fileno())
        client.bus.call_with_unix_fd_list_sync(
            PORTAL, DESKTOP, "org.freedesktop.portal.OpenURI", "OpenFile",
            GLib.Variant("(sha{sv})", ("", index, {"ask": GLib.Variant("b", True)})), None,
            Gio.DBusCallFlags.NONE, 10000, descriptors, None)
        self.scene.dialog()
        self.scene.capture().save(str(self.scene.output("open-file-with")))
        for key in ("tab", "space", "tab", "tab", "tab", "enter"):
            self.scene.keyboard.press(key)
        self.scene.until(lambda: any(one.exists() for one in self.opened.values()), "the program")
        name = next(name for name, one in self.opened.items() if one.exists())
        self.assertEqual(self.written(name)[0], str(file))


if __name__ == "__main__":
    unittest.main()
