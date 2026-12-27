#!/usr/bin/env python3
"""An unmodified browser using the portals: throwaway profile, one local page, nothing from the network."""

from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import threading
import unittest

from portal_scene import PortalScene
from portal_services import CONSENT

PAGE = Path(__file__).with_name("firefox_page.html")
FILE_INPUT, SHARE_BUTTON = (200, 100), (200, 300)
PREFERENCES = {
    "widget.use-xdg-desktop-portal.file-picker": 1,
    # The browser's own question comes before the portal's and is not under test.
    "media.navigator.permission.disabled": True,
    "browser.aboutwelcome.enabled": False,
    "browser.shell.checkDefaultBrowser": False,
    "browser.startup.homepage_override.mstone": "ignore",
    "termsofuse.bypassNotification": True,
    "datareporting.policy.dataSubmissionEnabled": False,
    "toolkit.telemetry.enabled": False,
    "app.normandy.enabled": False,
    "app.update.enabled": False,
    "extensions.update.enabled": False,
    "network.captive-portal-service.enabled": False,
    "network.connectivity-service.enabled": False,
    "browser.safebrowsing.downloads.remote.enabled": False,
    # Whatever is left cannot go anywhere but the test page.
    "network.proxy.type": 1,
    "network.proxy.http": "127.0.0.1",
    "network.proxy.http_port": 9,
    "network.proxy.ssl": "127.0.0.1",
    "network.proxy.ssl_port": 9,
    "network.proxy.no_proxies_on": "127.0.0.1",
}


class FirefoxTest(unittest.TestCase):
    def setUp(self):
        self.reports = {}
        reports = self.reports

        class Handler(BaseHTTPRequestHandler):
            def do_GET(self):
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
                self.end_headers()
                self.wfile.write(PAGE.read_bytes())

            def do_POST(self):
                body = self.rfile.read(int(self.headers["Content-Length"]))
                reports[self.path.strip("/")] = json.loads(body)
                self.send_response(204)
                self.end_headers()

            def log_message(self, *_):
                pass

        server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        self.addCleanup(server.server_close)
        self.addCleanup(server.shutdown)
        self.scene = PortalScene({**CONSENT, "FileChooser": "gtk"})
        self.addCleanup(self.scene.close)
        self.scene.install_entry("firefox", "Firefox")
        self.shared = self.scene.open_window()
        profile = self.scene.session.home / "profile"
        profile.mkdir()
        (profile / "user.js").write_text("".join(
            f"user_pref({json.dumps(name)}, {json.dumps(value)});\n" for name, value in PREFERENCES.items()))
        self.browser = self.scene.open_window(
            "/usr/bin/firefox", "--no-remote", "--profile", profile, "--kiosk",
            f"http://127.0.0.1:{server.server_port}/")
        self.report("ready", 30)
        self.scene.capture()

    def report(self, name, timeout=15):
        self.scene.until(lambda: name in self.reports, f"'{name}' from the page: {self.reports}", timeout)
        return self.reports[name]

    def test_opens_a_file(self):
        chosen = self.scene.files / "chosen.txt"
        chosen.write_text("chosen content")
        self.scene.pointer.click(*FILE_INPUT)
        self.scene.until(lambda: self.scene.windows("xdg-desktop-portal-gtk"), "the file dialog")
        self.scene.capture()
        self.scene.keyboard.press("ctrl", "l")
        self.scene.keyboard.type("files")
        self.scene.keyboard.press("enter")
        self.scene.capture()
        self.scene.keyboard.press("ctrl", "l")
        self.scene.keyboard.type("chosen.txt")
        self.scene.capture()
        self.scene.keyboard.press("enter")
        self.assertEqual(self.report("file"), {"name": "chosen.txt", "content": "chosen content"})

    def test_shares_one_window_and_stops(self):
        self.scene.pointer.click(*SHARE_BUTTON)
        self.scene.choose(2)
        picture = self.report("picture")
        self.assertEqual((picture["width"], picture["height"]), (self.shared["width"], self.shared["height"]))
        red, green, blue = picture["pixels"]
        self.assertTrue(blue > green > red and blue > 150, picture["pixels"])
        notice = self.scene.until(self.scene.notices, "the notice")[0]
        self.scene.pointer.click(notice["x"] + 300, notice["y"] + notice["height"] / 2)
        self.report("ended")
        self.scene.until(lambda: not self.scene.services.video_nodes(), "streams to end")

    def test_refused_sharing_reaches_the_page_as_an_error(self):
        self.scene.pointer.click(*SHARE_BUTTON)
        self.scene.dialog()
        self.scene.keyboard.press("escape")
        self.assertIn(self.report("refused")["name"], ("NotAllowedError", "AbortError", "NotFoundError"))
        self.assertEqual(self.scene.services.video_nodes(), [])


if __name__ == "__main__":
    unittest.main()
