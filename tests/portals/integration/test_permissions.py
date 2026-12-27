#!/usr/bin/env python3
"""Spec 0023, R8: what the central service remembers, in the settings of Orla, with its real store in a session of its own."""

import time
import unittest

from portal_client import ACCEPTED
from portal_scene import BUILD, PortalScene
from portal_services import CONSENT

STORE = ("org.freedesktop.impl.portal.PermissionStore", "/org/freedesktop/impl/portal/PermissionStore",
         "org.freedesktop.impl.portal.PermissionStore")
KNOWN = "org.example.Known"
BUTTON = (907, 593)


class PermissionsTest(unittest.TestCase):
    def setUp(self):
        self.scene = PortalScene(CONSENT)
        self.addCleanup(self.scene.close)
        self.scene.install_entry(KNOWN, "Reuniões", Icon="firefox")

    def store(self, table, name, application, *permissions):
        self.scene.services.busctl(*STORE, "SetPermission", "sbssas", table, "true", name, application,
                                   str(len(permissions)), *permissions)

    def stored(self, table, name):
        return self.scene.services.busctl(*STORE, "Lookup", "ss", table, name)[0]

    def open_settings(self):
        self.scene.session.start(BUILD / "bin/orla-settings", "priv", private_home=True)
        window = self.scene.until(lambda: self.scene.windows("orla-settings") or self.scene.windows("org.orla.Settings"),
                                  "the settings", 20)[0]
        time.sleep(1)
        return window

    def test_a_withdrawn_permission_is_asked_again(self):
        known = self.scene.application(KNOWN)
        request = known.screenshot()
        self.scene.allow()
        self.assertEqual(request.wait()[0], ACCEPTED)
        self.assertEqual(self.stored("screenshot", "screenshot")[KNOWN], ["yes"])
        self.store("devices", "camera", KNOWN, "no")
        window = self.open_settings()
        self.scene.capture().save(str(self.scene.output("permissions")))
        # The first one below those of the files and of the notices: the pictures of the screen come before the camera.
        self.scene.pointer.click(window["x"] + BUTTON[0], window["y"] + BUTTON[1])
        self.scene.until(lambda: KNOWN not in self.stored("screenshot", "screenshot"), "the permission to go")
        self.assertEqual(self.stored("devices", "camera")[KNOWN], ["no"])
        # The page follows, and so does the application.
        self.scene.capture().save(str(self.scene.output("permissions-after")))
        request = known.screenshot()
        self.scene.dialog()
        self.scene.keyboard.press("escape")
        self.assertNotEqual(request.wait()[0], ACCEPTED)


if __name__ == "__main__":
    unittest.main()
