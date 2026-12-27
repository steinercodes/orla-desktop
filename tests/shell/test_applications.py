"""Spec 0012, R5 to R8: real applications through the dock and the menu of applications."""

from pathlib import Path
import json
import shutil
import unittest

from shell_scene import RIGHT_BUTTON, ShellTest, near, wait_for

BROWSER, TERMINAL = 1, 2
# Keeps the throwaway Firefox profile quiet and offline.
FIREFOX_PREFERENCES = {
    "browser.aboutwelcome.enabled": False,
    "browser.shell.checkDefaultBrowser": False,
    "browser.startup.page": 0,
    "browser.tabs.warnOnClose": False,
    "datareporting.policy.dataSubmissionEnabled": False,
    "network.proxy.allow_bypass": False,
    "network.proxy.failover_direct": False,
    "network.proxy.type": 1,
    "network.proxy.http": "127.0.0.1",
    "network.proxy.http_port": 9,
    "network.proxy.ssl": "127.0.0.1",
    "network.proxy.ssl_port": 9,
}


def own_firefox_state():
    """Names, sizes and times of the person's own Firefox files; contents are never read."""
    state = {}
    for directory in (Path.home() / ".mozilla", Path.home() / ".config/mozilla", Path.home() / ".cache/mozilla"):
        for path in directory.rglob("*"):
            info = path.lstat()
            state[str(path)] = (info.st_size, info.st_mtime_ns)
    return state


class ApplicationsTest(ShellTest):
    def use_with_dock(self, number, name):
        """Opens, minimizes and brings back an application with clicks on its place, and closes it with its menu."""
        scene = self.scene
        others = [window["id"] for window in scene.applications()]
        self.click_dock(number)
        window = wait_for(lambda: [w for w in scene.applications() if w["id"] not in others], name, 40)[0]
        self.assertIn(name, window["name"].lower())
        self.check_active(window["id"])
        self.click_dock(number)
        wait_for(lambda: self.state(window["id"])["minimized"], "the window put away")
        self.click_dock(number)
        wait_for(lambda: not self.state(window["id"])["minimized"], "the window back")
        self.check_active(window["id"])
        return window["id"]

    def state(self, window):
        return next((w for w in self.scene.applications() if w["id"] == window), None)

    def test_terminal(self):
        scene = self.open()
        first = self.use_with_dock(TERMINAL, "alacritty")
        # The first line of its menu is the window, then a line, and then "New window".
        self.click_dock(TERMINAL, button=RIGHT_BUTTON)
        self.pause()
        self.keyboard.press("down")
        self.keyboard.press("down")
        self.keyboard.press("enter")
        wait_for(lambda: len(scene.applications()) == 2, "a second window")
        second = next(w["id"] for w in scene.applications() if w["id"] != first)
        self.check_active(second)
        # With several windows, a click goes to the next one and never puts them away.
        self.click_dock(TERMINAL)
        self.check_active(first)
        self.click_dock(TERMINAL)
        self.check_active(second)
        # The last line closes both.
        self.click_dock(TERMINAL, button=RIGHT_BUTTON)
        self.pause()
        self.keyboard.press("up")
        self.keyboard.press("enter")
        scene.wait_for_applications(0)
        self.assertEqual(self.complaints(), [])

    @unittest.skipUnless(shutil.which("firefox"), "Firefox is not installed")
    def test_browser(self):
        before = own_firefox_state()
        # Without its rule of a new profile for each place where Firefox is installed.
        scene = self.open(environment={"MOZ_LEGACY_PROFILES": "1"})
        profiles = self.session.config / "mozilla/firefox"
        (profiles / "quiet").mkdir(parents=True)
        (profiles / "quiet/user.js").write_text("".join(
            f"user_pref({json.dumps(name)}, {json.dumps(value)});\n" for name, value in FIREFOX_PREFERENCES.items()))
        (profiles / "profiles.ini").write_text(
            "[Profile0]\nName=quiet\nIsRelative=1\nPath=quiet\nDefault=1\n\n[General]\nStartWithLastProfile=1\nVersion=2\n")
        window = self.use_with_dock(BROWSER, "firefox")
        wait_for((profiles / "quiet/prefs.js").exists, "the profile of the session in use")
        # With another application open, a click brings it to the front instead of putting it away.
        self.use_with_dock(TERMINAL, "alacritty")
        self.click_dock(BROWSER)
        self.check_active(window)
        self.click_dock(BROWSER, button=RIGHT_BUTTON)
        self.pause()
        self.keyboard.press("up")
        self.keyboard.press("enter")
        scene.wait_for_applications(1, 20)
        self.assertEqual(own_firefox_state(), before, "The person's own Firefox files changed")
        self.assertEqual(self.complaints(), [])

    def install(self, name, title, command, **fields):
        directory = Path(self.session.environment["XDG_DATA_HOME"]) / "applications"
        directory.mkdir(parents=True, exist_ok=True)
        extra = "".join(f"{key}={value}\n" for key, value in fields.items())
        (directory / f"{name}.desktop").write_text(
            f"[Desktop Entry]\nType=Application\nName={title}\nExec={command}\n{extra}")

    def search(self, text):
        """In the menu of applications, and opens the first result."""
        overlays = len(self.scene.surfaces())
        self.scene.command("ToggleLauncher")
        wait_for(lambda: len(self.scene.surfaces()) > overlays, "the menu of applications")
        self.pause()
        self.keyboard.type(text)
        self.pause()
        self.keyboard.press("enter")

    def test_menu_of_applications(self):
        scene = self.open()
        home = self.session.home
        writer = home / "writer.sh"
        writer.write_text(f'#!/bin/sh\nfor each; do echo "$each"; done > {home}/written\necho "$HOME" > {home}/home\n')
        writer.chmod(0o700)
        # Installed while the shell is open. What a shell would run stays an argument.
        self.install("notes", "Anotações Rápidas", f'{writer} "two words" "\\\\$(touch {home}/owned)" %U',
                     Comment="Escreve lembretes")
        self.install("broken", "Zzz quebrado", "/does/not/exist")
        window = self.start_application()
        self.pause(1.5)
        self.search("anotacoes")
        wait_for((home / "written").exists, "the application found by its name without accents")
        self.pause()
        self.assertEqual((home / "written").read_text().splitlines(), ["two words", f"$(touch {home}/owned)"])
        self.assertFalse((home / "owned").exists())
        self.assertEqual((home / "home").read_text().strip(), str(home))
        self.check_active(window)
        (home / "written").unlink()
        self.search("lembretes")
        wait_for((home / "written").exists, "the application found by its description")
        self.check_active(window)
        # One that does not open tells why, in a message at the bottom that goes away.
        before = len(scene.surfaces())
        self.search("quebrado")
        wait_for(lambda: len(scene.surfaces()) == before + 1, "the message")
        self.check_active(window)
        self.capture("message")
        wait_for(lambda: len(scene.surfaces()) == before, "the end of the message", 15)
        [complaint] = self.complaints()
        self.assertIn('"broken.desktop" cannot be opened', complaint)

    def test_named_windows(self):
        """The dock of Cais: each window has its own place, with the title."""
        scene = self.open(style="cais")
        first, second = self.start_application(), self.start_application()
        # After the menu of applications, a line and the browser: .dk.lbl is 178 wide in the reference style.
        left, top, width, height = self.reference("cais")["items"][1]
        places = [left + width + 4 + 178 * index + 4 * index + 89 for index in range(2)]
        self.pointer.click(places[0], top + height / 2)
        self.check_active(first)
        self.pointer.click(places[1], top + height / 2)
        self.check_active(second)
        self.pointer.click(places[1], top + height / 2)
        wait_for(lambda: self.state(second)["minimized"], "the window put away")
        self.capture("named-windows")
        self.assertEqual(self.complaints(), [])

    def test_dock_that_hides(self):
        """The dock of Farol goes away for a window that needs its place, and returns to the pointer at the edge."""
        scene = self.open(style="farol")
        window = self.start_application()
        scene.place(window, 100, 100, 600, 400)
        resting = self.capture("dock-resting").crop(560, 820, 320, 78)
        scene.in_window(window, "w.setMaximize(true, true)")
        area = self.reference("farol")["area"]
        wait_for(lambda: near(scene.applications()[0]["area"], area), "the maximized window")
        self.pointer.move(720, 400)
        self.pause(0.6)
        hidden = self.capture("dock-hidden").crop(560, 820, 320, 78)
        self.assertNotEqual(hidden.data, resting.data)
        self.pointer.move(720, 899)
        self.pause(0.6)
        back = self.capture("dock-back").crop(560, 820, 320, 78)
        self.assertNotEqual(back.data, hidden.data)
        # There is nothing between the edge and the dock, but it does not go away while the pointer crosses that.
        self.pointer.move(699, 892)
        self.pause(0.1)
        self.click_dock(TERMINAL, style="farol")
        wait_for(lambda: self.state(window)["minimized"], "the window put away by the dock that returned")
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
