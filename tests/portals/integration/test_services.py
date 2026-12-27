#!/usr/bin/env python3
"""What the nested session offers, what happens when parts of it fail, and that the host notices nothing."""

import json
import os
from pathlib import Path
import signal
import subprocess
import unittest

from gi.repository import Gio, GLib

from portal_client import ACCEPTED, FAILED
from portal_scene import PortalScene
from portal_services import CONFIGURED, CONSENT
import private_runtime

# Offered by the central service itself, without a backend.
BUILT_IN = {"Camera", "GameMode", "Location", "MemoryMonitor", "NetworkMonitor", "PowerProfileMonitor",
            "ProxyResolver", "Realtime", "Trash"}
HOST_NAMES = ("org.freedesktop.portal.Desktop", "org.freedesktop.portal.Documents",
              "org.freedesktop.impl.portal.PermissionStore", "org.freedesktop.impl.portal.desktop.gtk",
              "org.freedesktop.impl.portal.desktop.gnome", "org.freedesktop.impl.portal.desktop.kde",
              "org.freedesktop.impl.portal.desktop.orla")


def host_state():
    """Read only. The owners of the portal names, the document mount, PipeWire and the user's pictures."""
    owners = json.loads(subprocess.run(["busctl", "--user", "--json=short", "list"],
                                       capture_output=True, text=True, check=True).stdout)
    runtime = Path(os.environ["XDG_RUNTIME_DIR"])
    folder = subprocess.run(["xdg-user-dir", "PICTURES"], capture_output=True, text=True, check=True).stdout.strip()
    nodes = json.loads(subprocess.run(["pw-dump"], capture_output=True, text=True, check=True).stdout)
    return {
        "owners": {entry["name"]: entry["pid"] for entry in owners if entry["name"] in HOST_NAMES},
        "documents": runtime / "doc" in private_runtime.mounts_below(runtime),
        "pipewire": (runtime / "pipewire-0").stat().st_ino,
        "kwin streams": sorted(node["id"] for node in nodes if "kwin" in json.dumps(node.get("info") or {}).lower()),
        "pictures": sorted((str(path), path.stat().st_mtime_ns) for path in Path(folder).rglob("*")),
    }


class ServicesTest(unittest.TestCase):
    def scene(self, *arguments, **options):
        scene = PortalScene(*arguments, **options)
        self.addCleanup(scene.close)
        return scene

    def test_host_keeps_its_portals_streams_and_pictures(self):
        before = host_state()
        scene = PortalScene(CONFIGURED)
        self.addCleanup(scene.close)
        scene.open_window()
        request = scene.client.screenshot()
        scene.allow()
        self.assertEqual(request.wait()[0], ACCEPTED)
        session = scene.client.create_share()
        request = scene.client.start_share(session)
        scene.choose(1)
        self.assertEqual(request.wait()[0], ACCEPTED)
        self.assertEqual(host_state(), before)
        runtime, home = scene.runtime.path, scene.session.home
        self.assertEqual(private_runtime.mounts_below(runtime), [runtime / "doc"])
        processes = [process.pid for process in scene.services.processes.values()]
        scene.close()
        self.assertEqual(host_state(), before)
        self.assertFalse(runtime.exists() or home.exists())
        self.assertEqual([pid for pid in processes if Path(f"/proc/{pid}").exists()], [])

    def test_applications_see_only_what_was_configured(self):
        scene = self.scene(CONFIGURED)
        # Access and the like are only for the central service.
        expected = {"FileChooser", "Inhibit", "Notification", "OpenURI", "ScreenCast", "Screenshot", "Settings"} | BUILT_IN
        offered = {name.rpartition(".")[2] for name in scene.services.interfaces()}
        self.assertEqual(offered - {"Registry"}, expected)

    def test_without_a_consent_backend_nothing_can_be_captured(self):
        scene = self.scene({"FileChooser": "gtk"})
        for ask in (scene.client.screenshot, scene.client.create_share):
            with self.assertRaisesRegex(GLib.Error, "UnknownMethod|No such interface"):
                ask()

    def test_backend_that_never_started_answers_with_an_error(self):
        scene = self.scene(CONSENT, backends=[])
        window = scene.open_window()
        self.assertNotEqual(self.outcome(scene, lambda: scene.client.screenshot().wait()[0]), ACCEPTED)
        self.assertNotEqual(self.outcome(scene, scene.client.create_share), ACCEPTED)
        self.assertEqual([entry["id"] for entry in scene.windows("orla-nested-client")], [window["id"]])

    def outcome(self, scene, ask):
        try:
            return ask()
        except (GLib.Error, RuntimeError):
            return FAILED

    def test_backend_killed_while_asking_and_while_sharing(self):
        scene = self.scene(CONSENT)
        window = scene.open_window()
        request = scene.client.screenshot()
        scene.dialog()
        scene.services.stop("orla", signal.SIGKILL)
        self.assertNotEqual(request.wait()[0], ACCEPTED)
        self.assertEqual(sorted(scene.services.pictures.rglob("*")), [])
        # Works again as soon as it is back, without restarting anything else.
        scene.services.start_backend("orla")
        session = scene.client.create_share()
        request = scene.client.start_share(session)
        scene.choose(2)
        self.assertEqual(request.wait()[0], ACCEPTED)
        self.assertNotEqual(scene.services.video_nodes(), [])
        # Sharing cannot outlive its notice, because both belong to one program.
        scene.services.stop("orla", signal.SIGKILL)
        scene.until(lambda: not scene.services.video_nodes(), "streams to end")
        self.assertEqual([entry["id"] for entry in scene.windows("orla-nested-client")], [window["id"]])

    def test_pipewire_killed_while_sharing(self):
        scene = self.scene(CONSENT)
        window = scene.open_window()
        session = scene.client.create_share()
        request = scene.client.start_share(session)
        scene.choose(2)
        self.assertEqual(request.wait()[0], ACCEPTED)
        scene.services.stop("pipewire", signal.SIGKILL)
        scene.until(lambda: scene.client.session_closed(session), "the application to be told")
        scene.until(lambda: not scene.notices(), "the notice to leave")
        self.assertEqual([entry["id"] for entry in scene.windows("orla-nested-client")], [window["id"]])

    def test_calling_the_backend_directly_still_asks(self):
        scene = self.scene(CONSENT)
        scene.client.bus.call(
            "org.freedesktop.impl.portal.desktop.orla", "/org/freedesktop/portal/desktop",
            "org.freedesktop.impl.portal.Screenshot", "Screenshot",
            GLib.Variant("(ossa{sv})", ("/org/orla/test", "org.example.Fake", "", {})), None,
            Gio.DBusCallFlags.NONE, 60000, None, None)
        scene.dialog()
        self.assertEqual(sorted(scene.services.pictures.rglob("*")), [])
        scene.keyboard.press("escape")


if __name__ == "__main__":
    unittest.main()
