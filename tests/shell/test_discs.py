#!/usr/bin/env python3
"""Spec 0020, R2 to R7: discs that a person puts in and takes out, in the notices, in the panel and in the settings, with a
UDisks2 that only exists for the test. No disc of this computer takes part."""

from pathlib import Path
import unittest

from quick_panel import OVERLAY, QuickPanel
from shell_scene import REFERENCE, wait_for

PASSWORD = "mar-aberto"  # The one of the invented discs.
CARD_X, _, _, _ = REFERENCE["cards ilhas"]["cards"][0]
BOTTOM = 886
# In the panel, by Tab: what comes after the options of the sound. There is no network and no Bluetooth.
AFTER_SOUND = 7


class DiscsTest(QuickPanel):
    def open(self, *arguments, system=("discs",), **options):
        scene = super().open(*arguments, system=system, appearance={"Motion": False}, prepare=self.install_viewer, **options)
        self.pause(1)
        return scene

    @staticmethod
    def install_viewer(session):
        """Who shows the folders in this session: it only writes which one."""
        directory = Path(session.environment["XDG_DATA_HOME"]) / "applications"
        directory.mkdir(parents=True, exist_ok=True)
        viewer = session.home / "viewer.sh"
        viewer.write_text(f'#!/bin/sh\nprintf "%s\\n" "$@" >> "{session.home}/folders"\n')
        viewer.chmod(0o755)
        (directory / "org.orla.TestFolders.desktop").write_text(
            f"[Desktop Entry]\nType=Application\nName=Pastas\nExec={viewer} %U\nMimeType=inode/directory;\nCategories=FileManager;\n")
        # Those of this computer are there too.
        (session.config / "mimeapps.list").write_text("[Default Applications]\ninode/directory=org.orla.TestFolders.desktop\n")

    def tell(self, *order):
        self.services.tell("discs", *order)

    def folders(self):
        file = self.session.home / "folders"
        return file.read_text().splitlines() if file.exists() else []

    def check_folder(self, name):
        """The folder of this disc is open."""
        wait_for(lambda: any(folder.endswith("/" + name) for folder in self.folders()), f"the folder of {name}, not {self.folders()}", 8)

    def cards(self):
        return any(one["layer"] == OVERLAY and one["area"][3] >= 800 and one["area"][2] < 500 for one in self.scene.surfaces())

    def check_card(self, wanted=True):
        wait_for(lambda: self.cards() == wanted, "a card" if wanted else "no card", 8)
        self.pause(0.4)

    def test_from_the_notice(self):
        """Nothing is opened before the person says so, and a click on the notice is enough (R2, R3)."""
        self.open()
        window = self.start_application()
        self.tell("put", "sda", "stick", 32_000_000_000, "ORLA")
        self.check_card()
        self.capture("discs-arrived")
        self.assertIsNone(self.services.was_asked("discs", patience=0.5), "it was opened without the person")
        self.check_active(window)
        self.pointer.click(CARD_X + 100, BOTTOM - 80)
        self.check_asked("discs", "mount", "sda1")
        self.check_folder("ORLA")
        self.check_card(False)
        self.assertEqual(self.complaints(), [])

    def test_from_the_panel(self):
        """Open, busy and out, by the keyboard (R3, R14)."""
        self.open()
        self.tell("put", "sda", "stick", 32_000_000_000, "ORLA")
        self.tell("put", "sdb", "card", 8_000_000_000, "raw:")
        self.check_card()
        self.open_panel()
        self.capture("discs-panel")
        self.go(AFTER_SOUND)
        self.keyboard.press("enter")
        self.check_folder("ORLA")
        self.pause(0.5)
        self.capture("discs-open")
        self.check_closed()
        # Somebody uses it.
        self.tell("busy", "sda1")
        self.open_panel()
        self.go(AFTER_SOUND + 1)
        self.keyboard.press("enter")
        self.check_asked("discs", "unmount", "sda1")
        self.pause(0.5)
        self.capture("discs-busy")
        self.tell("free", "sda1")
        self.keyboard.press("enter")
        self.check_asked("discs", "unmount", "sda1")
        self.check_asked("discs", "power-off", "sda")
        self.pause(0.5)
        self.capture("discs-out")
        self.assertEqual(self.complaints(), [])

    def test_password(self):
        """The question is over everything, the wrong one is told, and it stays nowhere (R5)."""
        self.open()
        window = self.start_application()
        self.tell("put", "sda", "stick", 32_000_000_000, "encrypted:COFRE")
        self.check_card()
        self.pointer.click(CARD_X + 100, BOTTOM - 80)
        self.check_question()
        self.capture("discs-password")
        self.assertIsNone(self.scene.active())
        self.keyboard.type("senha-errada")
        self.keyboard.press("enter")
        self.check_asked("discs", "unlock", "sda1")
        self.pause(0.5)
        self.check_question()
        self.capture("discs-password-wrong")
        self.keyboard.type(PASSWORD)
        self.keyboard.press("enter")
        self.check_folder("COFRE")
        self.check_question(False)
        self.check_active(window)
        self.check_nowhere("senha-errada")
        self.check_nowhere(PASSWORD)
        # Another one, and the person gives up.
        self.tell("put", "sdb", "stick", 32_000_000_000, "encrypted:SEGUNDO")
        self.check_card()
        self.pointer.click(CARD_X + 100, BOTTOM - 80)
        self.check_question()
        self.keyboard.press("escape")
        self.check_question(False)
        self.check_active(window)
        # It leaves while the question is there.
        self.open_panel()
        self.go(AFTER_SOUND + 2)
        self.keyboard.press("enter")
        self.check_question()
        self.tell("pull", "sdb")
        self.check_question(False)
        self.assertEqual(self.complaints(), [])

    def test_taken_out_too_early(self):
        """Only one that was open leads to a warning (R4)."""
        self.open()
        self.tell("put", "sda", "stick", 32_000_000_000, "ORLA")
        self.check_card()
        self.tell("pull", "sda")
        self.check_card(False)
        self.tell("put", "sdb", "stick", 32_000_000_000, "AREIA")
        self.check_card()
        self.pointer.click(CARD_X + 100, BOTTOM - 80)
        self.check_folder("AREIA")
        self.check_card(False)
        self.tell("pull", "sdb")
        self.check_card()
        self.capture("discs-too-early")
        self.assertEqual(self.complaints(), [])

    def test_from_the_settings(self):
        """The storage of this session, whose files are few, and its discs (R7)."""
        self.open()
        photos = self.session.home / "Fotos"
        photos.mkdir()
        for number, size in enumerate((900_000, 300_000)):
            (photos / f"praia-{number}.jpg").write_bytes(b"\0" * size)
        (self.session.home / "notas.txt").write_bytes(b"\0" * 400_000)
        (self.session.home / "onda.mp3").write_bytes(b"\0" * 700_000)
        self.tell("put", "sda", "stick", 32_000_000_000, "VIAGEM")
        self.tell("put", "sdb", "stick", 32_000_000_000, "encrypted:COFRE")
        self.check_card()
        window = self.run_settings("store")
        self.pause(0.5)
        self.capture("discs-settings")
        self.find("VIAGEM")
        self.keyboard.press("space")
        self.check_folder("VIAGEM")
        self.find("32 GB")
        self.keyboard.press("space")
        self.pause()
        self.capture("discs-settings-password")
        self.keyboard.type(PASSWORD)
        self.keyboard.press("enter")
        self.check_folder("COFRE")
        self.check_active(window)
        self.pause(0.5)
        self.capture("discs-settings-open")
        self.check_nowhere(PASSWORD)
        self.find("COFRE")
        self.keyboard.press("tab")
        self.keyboard.press("space")
        self.check_asked("discs", "lock", "sdb1")
        self.check_asked("discs", "power-off", "sdb")
        self.pause(0.5)
        self.capture("discs-settings-out")
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
