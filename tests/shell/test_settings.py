#!/usr/bin/env python3
"""Spec 0014: the settings of Orla in a real session, with its shell, its frame and the shortcuts of KWin."""

import itertools
import os
import subprocess
import time
import unittest

from placed_windows import PlacedWindows
from shell_scene import BUILD, RIGHT_BUTTON, SANITIZED, near, wait_for
from simulated_services import SimulatedServices
from test_session import own_preferences
import kscreen
from listener import Listener
import screen

PROGRAM = BUILD / "bin/orla-settings"
NAME = "orla-settings"
# The most that a person waits for a change (R2).
PROMPT = 1
# Of a page, inside of the window: its title and its note, without what the pointer or the time change.
HEADING = (260, 45, 620, 60)
PAGE = (260, 45, 700, 600)


class SettingsTest(PlacedWindows):
    def run_settings(self, *arguments):
        """As the shell does. Another one of these ends by itself, after it gave its arguments to the first."""
        return self.session.start(PROGRAM, *arguments, private_home=True, stderr=self.scene.log)

    def window(self):
        found = [window for window in self.scene.windows() if window["name"] == NAME]
        self.assertLessEqual(len(found), 1, "one window at most")
        return found[0] if found else None

    def show(self, section):
        """Opens them for the first time, or goes to another section."""
        self.run_settings(section)
        wait_for(lambda: self.window() and self.window()["active"], "the settings")
        self.pause(0.6)
        return self.window()["id"]

    def find(self, text):
        """By keyboard, as a person can: the first setting with this text gets the focus."""
        self.keyboard.press("ctrl", "f")
        self.keyboard.type(text)
        self.pause(0.15)
        self.keyboard.press("enter")
        self.pause(0.25)

    def part(self, name, area):
        """Of the page, which has no glass: the same wherever the window is."""
        x, y, width, height = area
        left, top, _, _ = self.window()["area"]
        return self.capture(name).crop(int(left) + x, int(top) + y, width, height)

    def heading(self):
        return self.part("heading", HEADING)

    def page(self, name):
        return self.part(name, PAGE)

    def stored(self):
        return self.scene.preferences.read_text()

    def check_prompt(self, probe, description):
        started = time.monotonic()
        wait_for(probe, description, 5, 0.02)
        # The question itself takes a part of it.
        self.assertLess(time.monotonic() - started, PROMPT + 0.3, description)

    def desktops(self):
        return self.session.evaluate("workspace.desktops.map(d => d.name)")

    def test_opens_from_everywhere(self):
        """The menus, the key and the dock, always in the same window and in the section that each one tells (R13)."""
        self.open(appearance={"Motion": False}, desktop={"Clock": False, "Pins": "browser,terminal,org.orla.Settings.desktop"})
        headings = {}
        for section in ("home", "style", "wall", "bar", "dock", "about"):
            self.show(section)
            headings[section] = self.heading()
        for one, other in itertools.combinations(headings.values(), 2):
            self.assertFalse(one.same_as(other))
        window = self.window()

        def check(section):
            wait_for(lambda: self.window() and self.window()["active"], "the settings in front")
            self.pause(0.4)
            wait_for(lambda: headings[section].same_as(self.heading()), section, 3)
            self.assertEqual(self.window()["pid"], window["pid"])

        def from_menu(place, *keys):
            self.scene.in_window(window["id"], "w.minimized = true")
            self.pause(0.4)
            place()
            self.pause(0.3)
            for key in keys:
                self.keyboard.press(key)
            self.keyboard.press("enter")

        def menu_of_orla():
            self.scene.command("FocusBar")
            self.pause()
            self.keyboard.press("enter")

        from_menu(menu_of_orla)
        check("about")
        # Of the desktop, before the line for a new one.
        from_menu(lambda: self.pointer.click(300, 600, button=RIGHT_BUTTON), "up", "up", "up")
        check("style")
        from_menu(lambda: self.pointer.click(300, 600, button=RIGHT_BUTTON), "up", "up")
        check("wall")
        # The last line of the menus of the bar and of the dock.
        from_menu(lambda: self.pointer.click(12, 10, button=RIGHT_BUTTON), "up")
        check("bar")
        from_menu(lambda: self.pointer.click(608, 827, button=RIGHT_BUTTON), "up")
        check("dock")
        # Without a section, they stay where they were.
        for open_again in (lambda: self.keyboard.press("meta", ","), lambda: self.pointer.click(720 + 54, 856)):
            self.scene.in_window(window["id"], "w.minimized = true")
            self.pause(0.4)
            open_again()
            check("dock")
        # From another desktop too.
        self.session.evaluate("workspace.currentDesktop = workspace.desktops[1], 1")
        self.show("home")
        check("home")
        self.assertEqual(self.complaints(), [])

    def test_changes_reach_the_session(self):
        """From the control to the shell, to the frame of KWin and to the windows, in less than a second (R2)."""
        scene = self.open(appearance={"Motion": False})
        window = self.show("look")
        area = {style: self.reference(style)["area"] for style in ("ilhas", "horizonte")}
        self.find("horizonte")  # A name of a style is not a setting: nothing changes.
        self.assertTrue(near(scene.work_area(), area["ilhas"]))
        # The next option of each choice.
        self.find("posicao")
        self.keyboard.press("right")
        self.check_prompt(lambda: "BarPosition=bottom" in self.stored(), "the stored position of the bar")
        self.check_prompt(lambda: scene.work_area()[1] == 8, "the bar at the bottom")
        self.keyboard.press("left")
        self.check_prompt(lambda: near(scene.work_area(), area["ilhas"]), "the bar at the top")
        # The space around a maximized window.
        scene.in_window(window, "w.setMaximize(true, true)")
        self.pause(0.4)
        self.find("espaco entre")
        self.keyboard.press("home")
        self.check_prompt(lambda: self.window()["area"][0] == 0, "a window without a space around it")
        scene.in_window(window, "w.setMaximize(false, false)")
        self.pause(0.4)
        # The theme, in the settings, in the bar and in the frame.
        x, y, width, _ = self.window()["area"]
        bar_x, bar_y, _, bar_height = self.reference()["islands"][0]
        spots = {"the title": (x + width / 2, y + 6), "the page": (x + width - 40, y + 60), "the bar": (bar_x + 5, bar_y + bar_height / 2)}
        light = screen.settled_capture(self.session)
        self.run_settings("access")
        self.find("sem transparencia")
        self.keyboard.press("space")
        self.check_prompt(lambda: "HighContrast=true" in self.stored(), "the stored contrast")
        self.keyboard.press("space")
        scene.change("Appearance", Theme="dark")
        for name, (left, top) in spots.items():
            self.assertGreater(sum(light.pixel(int(left), int(top))), 450, name)
            self.check_prompt(lambda: sum(screen.capture(self.session).pixel(int(left), int(top))) < 300, f"{name} in the dark")
        self.capture("settings-dark")
        self.assertEqual(self.complaints(), [])

    def test_changes_of_others_appear(self):
        """The page shows what another program chose, as if it had just been opened (R3)."""
        scene = self.open(appearance={"Motion": False})
        changed = {"dock": {"DockSize": 64, "DockMagnifies": True}, "windows": {"ButtonStyle": "discs", "WindowsSnap": False}}
        for section, values in changed.items():
            with self.subTest(section=section):
                program = self.run_settings(section)
                self.show(section)
                before = self.page(f"outside-{section}-before")
                scene.change("Desktop", **values)
                wait_for(lambda: not before.same_as(self.page(f"outside-{section}")), "another page", 3)
                after = self.page(f"outside-{section}")
                scene.in_window(self.window()["id"], "w.closeWindow()")
                wait_for(lambda: not self.window() and program.poll() is not None, "the end of the settings")
                self.show(section)
                self.assertTrue(after.same_as(self.page(f"outside-{section}-again")), "not as when it opens")
        self.assertEqual(self.complaints(), [])

    def test_own_style(self):
        """An arrangement that was saved comes back exactly, also in the next session (R4)."""
        scene = self.open(profile=f"test-{os.getpid()}", appearance={"Motion": False})
        scene.change("Desktop", DockPosition="left", DockSize=64, Gap=20, BarStyle="full")
        self.pause(0.5)
        area = scene.work_area()
        window = self.show("style")
        x, y, _, _ = self.window()["area"]
        self.pointer.click(x + 860, y + 616)  # "Save as a style".
        self.pause(0.4)
        self.keyboard.type("Oficina")
        self.keyboard.press("enter")
        wait_for(lambda: "Oficina" in self.stored(), "the own style")
        self.pointer.click(x + 386, y + 240)
        wait_for(lambda: near(scene.work_area(), self.reference()["area"]), "the style Ilhas")
        # Below the six of Orla.
        self.keyboard.press("down")
        self.keyboard.press("down")
        self.capture("own-style")
        self.keyboard.press("enter")
        self.check_prompt(lambda: near(scene.work_area(), area), "the own style in use")
        for value in ("DockPosition=left", "DockSize=64", "Gap=20", "BarStyle=full"):
            self.assertIn(value, self.stored())
        scene.in_window(window, "w.closeWindow()")
        self.pause(0.3)
        scene = self.open_again()
        self.assertTrue(near(scene.work_area(), area))
        self.assertIn("Oficina", self.stored())
        self.assertEqual(self.complaints(), [])

    def test_desktops(self):
        """They change in KWin, and the windows of one that is removed stay open (R6)."""
        scene = self.open(appearance={"Motion": False})
        terminal = self.start_application()
        self.show("desks")
        scene.in_window(terminal, "w.desktops = [workspace.desktops[1]]")
        self.find("nova area")
        self.keyboard.press("space")
        self.check_prompt(lambda: self.desktops() == ["Área 1", "Área 2", "Área 3"], "a third desktop")
        self.assertEqual(self.session.evaluate("workspace.desktops.indexOf(workspace.currentDesktop)"), 0)
        self.find("area 3")
        self.keyboard.press("ctrl", "a")
        self.keyboard.type("estudos")
        self.keyboard.press("enter")
        self.check_prompt(lambda: self.desktops() == ["Área 1", "Área 2", "estudos"], "its new name")
        # From the name to the button that moves it up.
        self.keyboard.press("tab")
        self.keyboard.press("space")
        self.check_prompt(lambda: self.desktops() == ["Área 1", "estudos", "Área 2"], "its new place")
        self.capture("settings-desktops")
        # The one with the window is the third one now: its name, up, and the trash.
        self.find("area 3")
        self.keyboard.press("tab")
        self.keyboard.press("tab")
        self.keyboard.press("space")
        self.check_prompt(lambda: self.desktops() == ["Área 1", "estudos"], "only two desktops")
        self.assertIn(terminal, [window["id"] for window in scene.applications()])
        self.assertEqual(self.complaints(), [])

    def test_new_keys(self):
        """Recorded with real keys, which do nothing else meanwhile. Restored together (R7 and R8)."""
        scene = self.open(appearance={"Motion": False}, desktop={"Clock": False})
        wait_for(lambda: "[Shortcuts]" in self.stored(), "the keys of Orla")
        self.pause(0.5)
        original = self.registry()
        window = self.show("keys")
        action, press = "kwin: OrlaDown", self.keyboard.press
        self.find("restaurar ou minimizar")
        rest = self.capture("keys-rest").data
        press("enter")
        self.pause(0.3)
        self.assertNotEqual(self.capture("keys-recording").data, rest)
        # Keys that already do something are refused, and do not do it: the terminal, the menu and one of the applications.
        surfaces = len(scene.surfaces())
        for keys in (("meta", "t"), ("meta", "k"), ("ctrl", "j"), ("meta", "m")):
            press(*keys)
            self.pause(0.3)
        self.capture("keys-refused")
        self.assertEqual(len(scene.surfaces()), surfaces)
        self.assertEqual([w["id"] for w in scene.applications()], [window])
        self.assertFalse(self.window()["minimized"])
        self.assertEqual(self.registry(), original)
        press("escape")
        self.pause(0.3)
        press("meta", "t")
        scene.wait_for_applications(2)
        press("meta", "x")
        scene.wait_for_applications(1)
        self.assertEqual(self.registry(), original)
        # Now one that is free. The old one does nothing any more.
        self.show("keys")
        self.find("restaurar ou minimizar")
        press("enter")
        self.pause(0.3)
        press("meta", "j")
        wait_for(lambda: self.registry()[action] == ["Meta+J"], f"the new key, not {self.registry()[action]}", 5)
        self.capture("keys-changed")
        self.pause(0.3)
        press("meta", "down")
        self.pause(0.5)
        self.assertFalse(self.window()["minimized"])
        press("meta", "j")
        wait_for(lambda: self.window()["minimized"], "the action of the new key")
        self.show("keys")
        self.find("voltar aos atalhos originais")
        press("space")
        wait_for(lambda: self.registry() == original, "the original keys", 5)
        self.pause(0.3)
        press("meta", "down")
        wait_for(lambda: self.window()["minimized"], "the action of the original key")
        self.assertEqual(self.complaints(), [])

    def test_opens_with_the_session(self):
        """Once, and not when only the shell starts again (R10)."""
        self.open(profile=f"test-{os.getpid()}", supervised=True)
        self.show("apps")
        self.find("opengl")  # From the description of Alacritty, which also is an option of the terminal.
        self.keyboard.press("space")
        file = self.session.config / "autostart/orla-Alacritty.desktop"
        self.check_prompt(file.exists, "its file")
        self.assertIn("OnlyShowIn=Orla;", file.read_text())
        self.scene.in_window(self.window()["id"], "w.closeWindow()")
        self.pause(0.5)
        # One of another desktop, which Orla does not open.
        (file.parent / "other.desktop").write_text("[Desktop Entry]\nType=Application\nName=Other\nExec=touch other-opened\n")
        scene = self.open_again(supervised=True)
        scene.wait_for_applications(1)
        self.pause(1)
        before = scene.kill_shell()
        wait_for(lambda: scene.shell_pid() not in (None, before), "another shell")
        scene.wait_for_surfaces()
        self.pause(1.5)
        self.assertEqual(len(scene.applications()), 1)
        self.assertFalse((self.session.home / "other-opened").exists())

    def test_default_applications(self):
        """The browser and the terminal of the dock, of the keys and of the links. Only in Orla (R9)."""
        before = own_preferences()
        scene = self.open(appearance={"Motion": False})
        wait_for(lambda: "[Shortcuts]" in self.stored(), "the keys of Orla")
        entries = self.session.directory() / "data/applications"
        self.assertEqual(str(entries.parent), self.session.environment["XDG_DATA_HOME"])
        entries.mkdir(parents=True, exist_ok=True)
        for name, more in (("Abrolhos", "MimeType=x-scheme-handler/http;x-scheme-handler/https;"), ("Zarpar", "Categories=TerminalEmulator;")):
            (entries / f"{name}.desktop").write_text(f"[Desktop Entry]\nType=Application\nName={name}\n"
                                                     f"Exec=alacritty --title {name}\n{more}\n")
        self.pause(5)  # The database of applications waits until the files are quiet.
        self.show("apps")
        self.find("navegador")
        # The list opens at the one in use, which is the first, and the others follow by name.
        for setting, key in (("browser", "down"), ("terminal", "end")):
            self.keyboard.press("enter")
            self.pause(0.3)
            self.keyboard.press(key)
            self.capture(f"list-{setting}")
            self.keyboard.press("enter")
            self.pause(0.5)
            self.keyboard.press("tab")
        self.assertIn("Terminal=Zarpar.desktop", self.stored())
        choice = self.session.config / "orladev-mimeapps.list"
        wait_for(choice.exists, "the choice of the browser")
        self.assertIn("x-scheme-handler/https=Abrolhos.desktop", choice.read_text())
        self.assertFalse((self.session.config / "mimeapps.list").exists())
        answer = subprocess.run(["xdg-mime", "query", "default", "x-scheme-handler/https"], env=self.session.environment,
                                capture_output=True, text=True, timeout=10)
        self.assertEqual(answer.stdout.strip(), "Abrolhos.desktop")

        def titles():
            return sorted(window["title"] for window in scene.applications() if window["name"] != NAME)
        self.click_dock(1, count=3)
        wait_for(lambda: len(titles()) == 1, "the browser from the dock")
        self.keyboard.press("meta", "t")
        wait_for(lambda: len(titles()) == 2, "the terminal from its key")
        self.assertEqual(titles(), ["Abrolhos", "Zarpar"])
        self.assertEqual(own_preferences(), before)

    def test_without_the_shell(self):
        """What needs it says so and waits, and the rest goes on (R14)."""
        scene = self.open(appearance={"Motion": False})
        self.show("desks")
        rest = self.heading()
        page = (260, 120, 700, 200)
        there = self.part("shell-there", page)
        scene.process.kill()
        scene.process.wait(5)
        wait_for(lambda: not there.same_as(self.part("shell-gone", page)), "the notice", 6)
        self.assertTrue(rest.same_as(self.heading()))
        self.find("nova area")
        self.keyboard.press("space")
        self.pause(0.3)
        self.assertEqual(len(self.desktops()), 2)
        # A preference does not need the shell.
        self.find("sempre maximizadas")
        self.keyboard.press("space")
        wait_for(lambda: "WindowsMaximize=true" in self.stored(), "the preference")
        self.run_settings("desks")
        scene.open()
        wait_for(lambda: there.same_as(self.part("shell-back", page)), "the desktops again", 8)
        self.find("nova area")
        self.keyboard.press("space")
        wait_for(lambda: len(self.desktops()) == 3, "a new desktop")
        self.assertEqual(self.complaints(), [])

    def test_preferences_that_cannot_be_written(self):
        """The old value stays, in the control too, and the person is told (R14)."""
        scene = self.open(appearance={"Motion": False})
        self.show("dock")
        self.find("ocultar")
        self.pause(3)  # Until the found row is as the others.
        written, before = self.stored(), self.page("not-written-before")
        area = scene.work_area()
        os.chmod(self.session.config, 0o500)
        try:
            self.keyboard.press("space")
            self.pause(0.4)
            self.assertTrue(not before.same_as(self.page("not-written")), "no message")
            self.pause(4)
            self.assertTrue(before.same_as(self.page("not-written-after")), "another value in the page")
            self.assertEqual(scene.work_area(), area)
        finally:
            os.chmod(self.session.config, 0o700)
        self.assertEqual(self.stored(), written)
        self.keyboard.press("space")
        wait_for(lambda: "DockHides=true" in self.stored(), "the preference")
        self.assertTrue(all("not saved" in line or "orlarc" in line for line in self.complaints()), self.complaints())

    def test_dock_is_ordered_by_dragging(self):
        """On the four sides of the screen, and a click still opens the application (R16)."""
        scene = self.open(appearance={"Motion": False}, desktop={"Pins": "browser,terminal,org.orla.Settings.desktop"})
        names = {"browser": 0, "terminal": 1, "org.orla.Settings.desktop": 2}
        across = {"bottom": 856, "left": 41, "right": 1399, "top": 84}

        def pins():
            line = next(line for line in self.stored().splitlines() if line.startswith("Pins="))
            return [names[name] for name in line.removeprefix("Pins=").split(",")]

        def spot(side, number, shift=0):
            along = -54 + 54 * number + shift
            return (720 + along, across[side]) if side in ("bottom", "top") else (across[side], 471.5 + along)
        order = [0, 1, 2]
        for side, start, end in (("bottom", 0, 2), ("left", 2, 0), ("top", 1, 0), ("right", 0, 1)):
            with self.subTest(side=side):
                scene.change("Desktop", DockPosition=side)
                self.pause(0.6)
                self.pointer.drag(spot(side, start), spot(side, end, 10 if end > start else -10), 16)
                order.insert(end, order.pop(start))
                wait_for(lambda: pins() == order, f"the order {order}, not {pins()}", 3)
                self.assertEqual(scene.applications(), [])
        # By keyboard, and less than a drag.
        scene.command("FocusDock")
        self.pause()
        self.keyboard.press("right")
        self.keyboard.press("ctrl", "down")
        order.insert(1, order.pop(0))
        wait_for(lambda: pins() == order, f"the order {order}, not {pins()}", 3)
        self.keyboard.press("escape")
        self.pointer.drag(spot("right", order.index(2)), [value + 3 for value in spot("right", order.index(2))], 3)
        wait_for(self.window, "the settings, from a click")
        self.assertEqual(pins(), order)
        self.assertEqual(self.complaints(), [])

    @unittest.skipIf(SANITIZED, "KWin cannot load the frame of this build")
    def test_no_seam_between_the_frame_and_the_window(self):
        """One surface, although two programs draw it, also while another window is in use (R1)."""
        scene = self.open(appearance={"Motion": False}, desktop={"Clock": False})
        settings = self.show("look")
        x, y, width, height = map(int, self.window()["area"])
        # Pairs of points at both sides: over the list, at its left and below it, and beside the page.
        pairs = [((x + 4, y + line), (x + 5, y + line)) for line in range(120, height - 40, 60)]
        pairs += [((x + column, y + 39), (x + column, y + 40)) for column in range(20, 200, 30)]
        # At the sides of the list, whose texts go down to the edge.
        pairs += [((x + column, y + height - 6), (x + column, y + height - 5)) for column in (9, 13, 17, 238, 241)]
        other_window = self.start_application("alacritty", "-o", "window.dimensions.columns=20", "-o", "window.dimensions.lines=4")
        self.scene.place(other_window, 1180, 60, 240, 160)
        for name, values in (("light", {"Theme": "light"}), ("dark", {"Theme": "dark"}), ("solid", {"Theme": "light", "Glass": 0}),
                             ("clear", {"Glass": 100}), ("contrast", {"HighContrast": True})):
            scene.change("Appearance", **values)
            for state, window in (("", settings), ("-behind", other_window)):
                with self.subTest(appearance=name, active=not state):
                    scene.in_window(window, "workspace.activeWindow = w")
                    self.check_active(window)
                    self.pause(0.5)
                    picture = self.capture(f"seam-{name}{state}")
                    for one, other in pairs:
                        difference = max(abs(a - b) for a, b in zip(picture.pixel(*one), picture.pixel(*other)))
                        # The wallpaper behind the glass changes from one point to the next one.
                        self.assertLessEqual(difference, 0 if name in ("solid", "contrast") else 6, f"{one} {other}")
        self.assertEqual(self.complaints(), [])

    def test_sizes_and_scales(self):
        """From the smallest window to an ultrawide screen (R15). The texts are measured in tests/qml/tst_settings.qml."""
        self.open(size=(2560, 1080), appearance={"Motion": False})
        window = self.show("look")
        for width, height in ((420, 400), (640, 700), (2560, 1080), (1000, 680)):
            self.scene.place(window, 0, 0, width, height)
            self.capture(f"settings-{width}x{height}")
        # Its corner cannot make it smaller.
        self.scene.place(window, 300, 100, 1000, 680)
        self.pointer.drag((1297, 777), (400, 200), 20)
        self.pause(0.4)
        self.assertTrue(near(self.window()["area"], [300, 100, 420, 400]), self.window()["area"])
        self.scene.place(window, 0, 0, 1000, 680)
        output = self.window()["output"]
        for scale in (1.25, 1.5, 2):
            with self.subTest(scale=scale):
                kscreen.configure(self.session, f"output.{output}.scale.{scale}")
                wait_for(lambda: near(self.session.evaluate("[workspace.activeScreen.geometry.width]"), [2560 / scale]), "the scale")
                self.pause(0.5)
                self.capture(f"settings-scale-{scale}", output)
        self.assertEqual(self.complaints(), [])

    def test_sounds(self):
        """Spec 0046: each one can be heard and turned off, and the desktop does it at once."""
        services = SimulatedServices()
        self.addCleanup(services.close)
        self.open(appearance={"Motion": False}, services=services, loaded={"LANGUAGE": "pt_BR"})

        def heard(act):
            listener = Listener(self.session.environment)
            self.pause(0.5)
            act()
            self.pause(1.2)
            return listener.stop()

        window = self.show("sound")
        self.find("Uma janela abre")
        self.capture("settings-sounds")
        self.assertEqual(heard(lambda: self.keyboard.press("space")), ["open"])
        self.keyboard.press("tab")
        self.keyboard.press("space")
        wait_for(lambda: "Silenced=open\n" in self.stored(), "the choice", 5)
        self.assertEqual(heard(self.start_application), [])
        # Only that one, and it can still be heard there.
        self.assertEqual(heard(lambda: self.keyboard.press("volumeup")), ["volume"])
        self.scene.in_window(window, "workspace.activeWindow = w")
        self.pause(0.3)
        self.keyboard.press("shift", "tab")
        self.assertEqual(heard(lambda: self.keyboard.press("space")), ["open"])
        self.keyboard.press("tab")
        self.keyboard.press("space")
        wait_for(lambda: "Silenced=open\n" not in self.stored(), "the other choice", 5)
        self.assertEqual(heard(self.start_application), ["open"])
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
