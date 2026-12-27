#!/usr/bin/env python3
"""Spec 0017: the networks and the Bluetooth devices, in the panel, in the settings and in what they ask, with services
that only exist for the test."""

import subprocess
import unittest

from quick_panel import OVERLAY, QuickPanel
from shell_scene import REFERENCE, near, wait_for
import kscreen

# In the panel, by Tab.
WIFI, NETWORKS, BLUETOOTH, DEVICES = range(4)
PASSWORD = "senha-inventada"  # The one that the invented network takes.
HOME = "4f726c612d43617361"
HEADSET = "/org/bluez/hci0/dev_00_00_00_00_00_01"
# The rows of the page of the networks, as they are at first.
CURRENT, FAROL, CAFE, HOME_24, GUESTS, NEIGHBOR = range(6)
# Of the devices, after a search.
OLD, SPEAKER, PHONE, PAD, READER, MOUSE, KEYBOARD = range(1, 8)


class ConnectionsTest(QuickPanel):
    def open(self, *arguments, system=("network", "bluetooth"), **options):
        # What turns while it waits would never let the screen settle.
        scene = super().open(*arguments, system=system, appearance={"Motion": False}, **options)
        if "network" in system:
            self.services.set_scene()
            self.pause(1)
        return scene

    def open_page(self, page):
        self.open_panel()
        self.go(page)
        self.keyboard.press("enter")
        self.pause()

    def click_row(self, page, number):
        x, y, width, height = REFERENCE[page]["quickRows"][number]
        self.pointer.click(x + width / 3, y + height / 2)

    def used_network(self):
        """What the service itself says."""
        def read(path, interface, name):
            return subprocess.run(["busctl", f"--address={self.services.environment['DBUS_SYSTEM_BUS_ADDRESS']}", "get-property",
                                   "org.freedesktop.NetworkManager", path, f"org.freedesktop.NetworkManager{interface}", name],
                                  capture_output=True, text=True, timeout=10).stdout.strip().split(" ", 1)[-1].strip('"')
        primary = read("/org/freedesktop/NetworkManager", "", "PrimaryConnection")
        return read(primary, ".Connection.Active", "Id") if primary not in ("", "/") else ""

    def check_network(self, name):
        wait_for(lambda: self.used_network() == name, f"{name or 'no network'}, not {self.used_network()}", 10)

    def search_devices(self):
        """In the settings. What it finds stays after its end."""
        self.find("modo de pareamento")
        self.keyboard.press("space")
        self.check_asked("bluetooth", "search")
        self.pause(1)
        self.find("modo de pareamento")
        self.keyboard.press("space")
        self.check_asked("bluetooth", "stop")

    def test_joins_with_a_password(self):
        self.open()
        window = self.start_application()
        self.check_network("Orla-Casa")
        self.open_page(NETWORKS)
        self.capture("connections-wifi")
        self.check_asked("network", "scan")
        self.click_row("wifi", FAROL)
        self.check_question()
        self.capture("connections-password")
        self.assertIsNone(self.scene.active())
        # Too short, wrong, and then the right one.
        self.keyboard.type("curta")
        self.keyboard.press("enter")
        self.pause(0.5)
        self.assertTrue(self.in_question())
        self.capture("connections-password-short")
        self.keyboard.type("-mas-errada")
        self.keyboard.press("enter")
        self.assertEqual(self.check_asked("network", "secret")[-1], False)
        self.pause(0.5)
        self.check_question()
        self.capture("connections-password-wrong")
        self.keyboard.type(PASSWORD)
        self.keyboard.press("enter")
        self.assertEqual(self.check_asked("network", "secret")[-1], True)
        self.check_question(False)
        self.check_network("Farol 5G")
        # The panel is still there, with the network that is used now. Then the window has the keyboard again.
        self.pause(0.5)
        self.capture("connections-joined")
        self.keyboard.press("escape")
        self.check_closed()
        self.check_active(window)
        self.check_nowhere(PASSWORD)
        self.check_nowhere("curta-mas-errada")
        self.assertEqual(self.complaints(), [])

    def test_giving_up(self):
        """Nothing stays halfway, and the network of before can be joined again (R4)."""
        self.open()
        for how in ("escape", "outside", "button"):
            with self.subTest(how=how):
                self.open_page(NETWORKS)
                self.click_row("wifi", FAROL)
                self.check_question()
                if how == "escape":
                    self.keyboard.press("escape")
                elif how == "outside":
                    self.pointer.click(300, 700)
                else:
                    self.keyboard.press("tab")
                    self.keyboard.press("tab")
                    self.keyboard.press("space")
                self.check_question(False)
                self.check_asked("network", "delete", "Farol 5G")
                self.check_network("")
                self.pause(0.5)
                self.capture("connections-given-up")
                self.keyboard.press("escape")
                self.check_closed()
                self.services.tell("network", "join", "Orla-Casa")
                self.check_network("Orla-Casa")
        self.open_page(NETWORKS)
        self.pause(0.5)
        self.assertEqual(self.complaints(), [])

    def test_from_the_settings(self):
        """The question is the one of the shell, over the window, which has the keyboard again after it."""
        self.open()
        window = self.run_settings("net")
        self.capture("connections-settings-net")
        # The first one of those nearby, after the switches, the network in use and what it has beside it.
        self.find("farol 5g")
        self.keyboard.press("space")
        self.check_question()
        self.capture("connections-settings-password")
        self.keyboard.type(PASSWORD)
        self.keyboard.press("enter")
        self.check_network("Farol 5G")
        self.check_question(False)
        self.check_active(window)
        self.pause(0.5)
        self.capture("connections-settings-joined")
        # One that does not say its name.
        self.services.tell("network", "hide", "Submarino", "WPA2")
        self.find("rede oculta")
        self.keyboard.press("space")
        self.pause(0.4)
        self.capture("connections-settings-hidden")
        self.keyboard.type("Submarino")
        self.keyboard.press("enter")
        self.check_question()
        self.keyboard.type(PASSWORD)
        self.keyboard.press("enter")
        self.check_network("Submarino")
        self.check_active(window)
        self.check_nowhere(PASSWORD)
        self.assertEqual(self.complaints(), [])

    def test_changes_of_other_programs(self):
        """The bar, the tile and the settings follow them (R2)."""
        self.open()
        self.run_settings("net")
        self.pause(1)
        connected = self.capture("connections-followed")
        self.services.tell("network", "leave")
        self.check_network("")
        wait_for(lambda: not connected.same_as(self.capture("connections-followed-left")), "another picture", 5)
        self.services.tell("network", "join", "Orla-Casa")
        self.check_network("Orla-Casa")
        self.services.tell("network", "plug")
        self.check_network("Cabo")
        self.pause(0.5)
        self.capture("connections-followed-cable")
        self.assertEqual(self.complaints(), [])

    def test_question_leaves_with_its_reason(self):
        """The service gives up, or falls while it asks (R10)."""
        self.open()
        self.open_page(NETWORKS)
        self.click_row("wifi", FAROL)
        self.check_question()
        self.services.tell("network", "leave")
        self.check_question(False)
        self.services.tell("network", "join", "Orla-Casa")
        self.check_network("Orla-Casa")
        self.pause(0.5)
        self.click_row("wifi", FAROL)
        self.check_question()
        self.services.tell("network", "stop")
        self.check_question(False)
        self.pause(0.5)
        self.capture("connections-without-the-service")
        self.services.tell("network", "start")
        self.services.tell("network", "save", "Orla-Casa", "WPA3")
        self.services.tell("network", "join", "Orla-Casa")
        self.check_network("Orla-Casa")
        self.assertEqual(self.complaints(), [])

    def test_pairing(self):
        """Each kind of device asks something else (R7)."""
        self.open()
        self.open_page(DEVICES)
        self.keyboard.press("tab")  # From the button that goes back to the one that searches.
        self.keyboard.press("space")
        self.check_asked("bluetooth", "search")
        self.pause(1)
        self.capture("connections-bluetooth")

        def paired(name):
            self.check_asked("bluetooth", "connect", name)
            self.check_question(False)
            self.pause(0.5)
        self.click_row("bt", PHONE)
        self.check_question()
        self.capture("connections-compare")
        self.pause(0.5)
        self.keyboard.press("enter")
        paired("celular")
        # What is paired goes up to the devices of the person, so the page is another one from here on.
        self.keyboard.press("escape")
        self.check_closed()
        window = self.run_settings("bt")
        self.search_devices()
        for name, search, answer in (("teclado", "teclado", None), ("leitor", "leitor", "123456"), ("antigo", "antigo", "0000"),
                                     ("controle", "controle mare", "")):
            with self.subTest(device=name):
                self.find(search)
                self.keyboard.press("space")
                self.check_question()
                self.capture(f"connections-pair-{name}")
                if answer is None:
                    self.services.tell("bluetooth", "typed")
                else:
                    self.pause(0.5)
                    self.keyboard.type(answer)
                    if name == "controle":
                        self.keyboard.press("tab")
                    self.keyboard.press("enter")
                paired(name)
                self.check_active(window)
        self.assertEqual(self.complaints(), [])

    def test_refused_pairing(self):
        self.open()
        window = self.run_settings("bt")
        self.search_devices()
        self.find("gaivota")
        self.keyboard.press("space")
        self.check_question()
        self.keyboard.press("escape")
        self.check_question(False)
        self.check_active(window)
        self.pause(0.5)
        self.assertIsNone(self.services.was_asked("bluetooth", "connect", patience=0.5))
        # The service gives up while it asks.
        self.find("gaivota")
        self.keyboard.press("space")
        self.check_question()
        self.services.tell("bluetooth", "cancel")
        self.check_question(False)
        self.assertEqual(self.complaints(), [])

    def test_search_ends_with_the_page(self):
        self.open()
        for how in ("page", "panel"):
            with self.subTest(how=how):
                self.open_page(DEVICES)
                self.keyboard.press("tab")
                self.keyboard.press("space")
                self.check_asked("bluetooth", "search")
                if how == "page":
                    self.keyboard.hold("shift")
                    self.keyboard.press("tab")
                    self.keyboard.release("shift")
                    self.keyboard.press("space")
                    self.check_asked("bluetooth", "stop")
                    self.keyboard.press("escape")
                else:
                    self.pointer.click(300, 700)
                    self.check_asked("bluetooth", "stop")
                self.check_closed()
        self.assertEqual(self.complaints(), [])

    def test_airplane_mode(self):
        """It gives back what was on, also after another session (R9)."""
        def radios():
            answers = []
            for service, path, interface, name in (
                    ("org.freedesktop.NetworkManager", "/org/freedesktop/NetworkManager", "org.freedesktop.NetworkManager", "WirelessEnabled"),
                    ("org.bluez", "/org/bluez/hci0", "org.bluez.Adapter1", "Powered")):
                answers.append(subprocess.run(["busctl", f"--address={self.services.environment['DBUS_SYSTEM_BUS_ADDRESS']}", "get-property",
                                               service, path, interface, name], capture_output=True, text=True, timeout=10).stdout.strip() == "b true")
            return answers
        self.open()
        self.run_settings("net")
        self.find("bluetooth de uma vez")
        self.keyboard.press("space")
        wait_for(lambda: radios() == [False, False], "no radio", 8)
        self.pause(0.5)
        self.capture("connections-airplane")
        self.open_panel()
        self.capture("connections-airplane-panel")
        self.keyboard.press("escape")
        self.check_closed()
        # The shell that comes after a failure knows it too.
        self.scene.kill_shell()
        self.scene.open()
        self.closed = len(self.scene.surfaces())
        self.find("bluetooth de uma vez")
        self.keyboard.press("space")
        wait_for(lambda: radios() == [True, True], "both radios", 8)
        # To turn one on ends the mode, which gives the other one back too, as in the prototype.
        self.keyboard.press("space")
        wait_for(lambda: radios() == [False, False], "no radio", 8)
        self.pause(0.5)
        self.open_panel()
        self.go(WIFI)
        self.keyboard.press("space")
        wait_for(lambda: radios() == [True, True], "both radios", 8)
        self.keyboard.press("escape")
        self.check_closed()
        self.assertEqual(self.complaints(), [])

    def test_page_of_the_network_from_the_panel(self):
        self.open()
        self.open_page(NETWORKS)
        self.click_row("wifi", CURRENT)
        self.check_closed()
        window = wait_for(lambda: [one for one in self.scene.applications() if one["name"] == "orla-settings"], "the settings", 15)[0]
        self.check_active(window["id"])
        self.pause(0.6)
        self.capture("connections-details")
        # From there the same window goes to another page, and keeps its size.
        self.scene.in_window(window["id"], "w.setMaximize(true, true)")
        self.pause(0.5)
        area = self.area(window["id"])
        self.open_page(DEVICES)
        x, y, width, height = REFERENCE["bt"]["quickRows"][0]
        self.services.tell("bluetooth", "connect", "fone")
        self.pause(0.5)
        self.pointer.click(x + width / 3, y + height / 2)
        self.check_closed()
        self.check_active(window["id"])
        self.pause(0.6)
        self.capture("connections-details-device")
        self.assertTrue(near(self.area(window["id"]), area), self.area(window["id"]))
        self.assertEqual(len(self.scene.applications()), 1)
        self.assertEqual(self.complaints(), [])

    def test_two_monitors(self):
        """The question comes where the person is."""
        self.open(outputs=2)
        self.pointer.move(self.size[0] + 700, 450)
        self.pause()
        x, y = self.button()
        self.pointer.click(self.size[0] + x, y)
        wait_for(self.is_open, "the panel", 5)
        self.panels = 1
        self.pause()
        self.go(NETWORKS)
        self.keyboard.press("enter")
        self.pause()
        x, y, width, height = REFERENCE["wifi"]["quickRows"][FAROL]
        self.pointer.click(self.size[0] + x + width / 3, y + height / 2)
        self.check_question()
        names = self.session.evaluate("workspace.screens.map(s => s.name)")
        self.assertEqual([one["output"] for one in self.scene.surfaces() if one["layer"] == OVERLAY and one["active"]], names[1:])
        # Its monitor goes away, and the question does not get lost with it.
        kscreen.configure(self.session, f"output.{names[1]}.disable")
        wait_for(lambda: len(self.session.evaluate("workspace.screens.map(s => s.name)")) == 1, "one monitor", 10)
        self.panels = 0
        self.pause(1)
        self.check_question()
        self.keyboard.type(PASSWORD)
        self.keyboard.press("enter")
        self.check_network("Farol 5G")
        self.check_question(False)
        self.assertEqual(self.complaints(), [])

    def test_only_a_cable(self):
        """As the computer where Orla is made."""
        self.open(system=("cable",))
        self.pause(0.5)
        self.capture("connections-cable-out")
        self.services.tell("network", "plug")
        self.check_network("Cabo")
        self.open_panel()
        self.capture("connections-cable")
        # Without anything to turn on, the tile leads to the settings.
        self.go(WIFI)
        self.keyboard.press("enter")
        self.check_closed()
        window = wait_for(lambda: [one for one in self.scene.applications() if one["name"] == "orla-settings"], "the settings", 15)[0]
        self.check_active(window["id"])
        self.pause(0.6)
        self.capture("connections-cable-settings")
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()
