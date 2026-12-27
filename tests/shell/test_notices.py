#!/usr/bin/env python3
"""Spec 0018, R2 to R7, R9, R11 and R12: notices of real programs, the panel with the calendar, and what stays of them."""

import os
from pathlib import Path
import stat
import unittest

from notice_scene import NoticeScene
from quick_panel import OVERLAY
from shell_scene import REFERENCE, STYLES, near, screen, wait_for
import kscreen
from test_keyboard import KeyboardTest

# In the corner of Ilhas, as the prototype has them: tests/visual/reference/shell.json.
CARD_X, _, CARD_WIDTH, _ = REFERENCE["cards ilhas"]["cards"][0]
BOTTOM = 886


class NoticesTest(NoticeScene):
    check_typing = KeyboardTest.check_typing

    def test_click_leads_to_the_application(self):
        scene = self.open(services=False)
        writer = self.start_application("alacritty", "-e", "sh")
        self.pause(0.5)
        self.tell("-a", "Alacritty", "Compilação concluída", "O projeto terminou em 42 s.")
        self.check_cards()
        # Who writes goes on writing, and a press beside the card reaches the desktop.
        self.check_typing(writer, "with-a-card")
        self.capture("notices-card")
        scene.in_window(writer, "w.minimized = true")
        self.pointer.click(CARD_X + 100, BOTTOM - 40)
        self.check_active(writer)
        self.check_cards(False)
        self.assertEqual(self.stored(), ["Compilação concluída"])
        self.assertEqual(self.complaints(), [])

    def test_chosen_action_goes_back(self):
        """To a script, by the button, and to a program of GTK, by the button and by the notice itself."""
        self.open(services=False)
        button = (CARD_X + 14 + 34 + 12 + 30, BOTTOM - 14 - 14)
        program = self.tell("-A", "folder=Abrir pasta", "-A", "later=Depois", "Cópia de segurança", "Faltam 3 GB.", wait=False)
        self.check_cards()
        self.capture("notices-actions")
        self.pointer.click(*button)
        self.assertEqual(program.communicate(timeout=10)[0].strip(), "folder")
        self.check_cards(False)
        for place, answer in ((button, "later"), ((CARD_X + 100, BOTTOM - 80), "open")):
            with self.subTest(answer=answer):
                written = self.session.home / f"answer-{answer}"
                program = self.run_program("gtk", written)
                self.check_cards()
                self.pointer.click(*place)
                wait_for(written.exists, "the answer", 5)
                self.pause(0.1)
                self.assertEqual(written.read_text(), answer)
                self.assertEqual(program.wait(10), 0)
                self.check_cards(False)
        self.assertEqual(self.complaints(), [])

    def test_time_on_the_screen(self):
        """They leave alone after 6.5 s, but not under the pointer. An urgent one stays."""
        self.open(services=False)
        self.pointer.move(CARD_X + 100, BOTTOM - 30)
        self.tell("Um aviso", "Que alguém ainda lê")
        self.check_cards()
        self.pointer.move(CARD_X + 110, BOTTOM - 30)
        self.pause(8)
        self.assertTrue(self.cards())
        self.pointer.move(300, 300)
        self.check_cards(False, 9)
        self.tell("-u", "critical", "Disco cheio", "Sobram 12 MB.")
        self.check_cards()
        self.pause(8)
        self.assertTrue(self.cards())
        # Its own button puts it away, and it stays in the list.
        self.pointer.click(CARD_X + CARD_WIDTH - 14 - 12, BOTTOM - 60)
        self.check_cards(False)
        self.check_stored("Disco cheio", "Um aviso")
        self.assertEqual(self.complaints(), [])

    def test_monitor_that_goes_away(self):
        """A card that stays until somebody answers goes to the one that is left."""
        self.open(outputs=2, services=False)
        first, second = self.session.evaluate("workspace.screenOrder.map(s => s.name)")
        self.tell("--urgency", "critical", "Fica até alguém ver")
        self.check_cards()
        kscreen.configure(self.session, f"output.{first}.disable")
        wait_for(lambda: self.session.evaluate("workspace.screens.map(s => s.name)") == [second], "one monitor less")
        self.check_cards()
        self.assertIn(second, {w["output"] for w in self.scene.surfaces() if w["layer"] == OVERLAY})
        self.assertEqual(self.complaints(), [])

    def test_quiet(self):
        """Do not disturb, and a program in silence: no card, and everything in the list (R5)."""
        scene = self.open(services=False)
        scene.change("Notices", Quiet=True)
        self.pause()
        self.tell("Em silêncio", "Este fica guardado.")
        self.tell("-u", "critical", "Urgente para ele", "Quem envia não decide.")
        self.check_stored("Urgente para ele", "Em silêncio")
        self.assertFalse(self.cards())
        self.capture("notices-quiet")
        scene.change("Notices", Quiet=False, Muted='["Alacritty.desktop"]')
        self.pause()
        self.tell("-a", "Alacritty", "Silenciado")
        self.check_stored("Silenciado", "Urgente para ele", "Em silêncio")
        self.assertFalse(self.cards())
        self.tell("Outro programa")
        self.check_cards()
        self.assertEqual(self.complaints(), [])

    def test_history(self):
        """After the next start, only for the person, and nowhere else (R6)."""
        profile = f"test-{os.getpid()}"
        self.open(services=False, profile=profile, appearance={"Motion": False})
        secret = "Consulta marcada para sexta"
        self.tell("-a", "Alacritty", "Clínica", secret)
        self.tell("-h", "boolean:transient:true", "Passageiro")
        self.check_stored("Clínica")
        self.assertEqual(stat.S_IMODE(self.file.stat().st_mode), 0o600)
        self.open_again(services=False, appearance={"Motion": False})
        self.closed = len(self.scene.surfaces())
        self.assertEqual(self.stored(), ["Clínica"])
        self.assertFalse(self.cards())
        self.open_calendar()
        self.capture("notices-history")
        # In no other file that the session wrote, and in no message.
        folder = self.session.config.parent
        found = [path for path in [self.log_path, *folder.rglob("*")]
                 if path.is_file() and path != self.file and secret.encode() in path.read_bytes()]
        self.assertEqual(found, [])
        x, y, _, _ = REFERENCE["cal ilhas"]["panel"][0]
        self.pointer.click(x + 680 - 12 - 4 - 15, y + 12 + 4 + 15)
        wait_for(lambda: not self.file.exists(), "no history", 5)
        self.assertEqual(self.complaints(), [])

    def test_calendar_by_keyboard(self):
        scene = self.open(services=False)
        window = self.start_application("alacritty", "-e", "sh")
        self.pause(0.5)
        for title in ("Primeiro", "Segundo"):
            self.tell(title, "Texto")
        self.check_cards()
        self.keyboard.press("meta", "n")
        wait_for(lambda: self.scene.active() is None, "the panel with the keyboard", 5)
        self.pause(0.5)
        self.capture("notices-calendar")
        with_panel = len(scene.surfaces())
        # Previous, next, the day, its way to the calendar, the three buttons, and the first notice.
        for _ in range(8):
            self.press("tab")
        # Its menu closes alone with Escape, and the panel stays.
        self.press("menu")
        wait_for(lambda: len(scene.surfaces()) > with_panel, "the menu", 5)
        self.capture("notices-menu")
        self.press("escape")
        wait_for(lambda: len(scene.surfaces()) == with_panel, "only the panel", 5)
        self.pause()
        self.press("delete")
        self.check_stored("Primeiro")
        self.press("escape")
        self.check_typing(window, "after-the-calendar")
        # The same key closes it too.
        self.keyboard.press("meta", "n")
        wait_for(lambda: self.scene.active() is None, "the panel again", 5)
        self.pause(0.5)
        self.keyboard.press("meta", "n")
        self.check_typing(window, "after-the-key")
        self.assertEqual(self.complaints(), [])

    def test_calendar_in_each_style(self):
        """From the time, with a bar or a dock at every side. A press outside closes it."""
        self.open()
        for style in STYLES:
            with self.subTest(style=style):
                self.scene.set_style(style)
                wait_for(lambda: near(self.scene.work_area(), self.reference(style)["area"]), "the work area of the style")
                self.pause(0.5)
                self.closed = len(self.scene.surfaces())
                self.open_calendar(style)
                self.capture(f"calendar-{style}")
                self.pointer.click(30, 450 if style != "leme" else 700) if style != "leme" else self.pointer.click(200, 700)
                self.check_closed()
        self.assertEqual(self.complaints(), [])

    def test_calendar_of_a_hidden_dock(self):
        """Without a bar the time is in the dock, and the key brings it back."""
        self.open(services=False, desktop={"BarPosition": "off", "DockHides": True}, style="farol")
        window = self.start_application()
        self.scene.in_window(window, "w.setMaximize(true, true)")
        self.pause(1)
        self.closed = len(self.scene.surfaces())
        self.keyboard.press("meta", "n")
        wait_for(self.is_open, "the calendar", 5)
        self.pause(0.6)
        self.capture("calendar-hidden-dock")
        self.press("escape")
        self.check_closed()
        self.check_active(window)
        self.assertEqual(self.complaints(), [])

    def test_agenda_on_the_desktop(self):
        """The menu of the desktop hides what comes next, and brings it back (R9)."""
        self.open(services=False, appearance={"Motion": False})
        area = (1186, 209, 236, 100)
        with_agenda = self.capture("agenda").crop(*area)

        def is_there():
            """The glass of the first picture may differ from the later ones by a few levels, which nobody sees."""
            now = screen.capture(self.session).crop(*area)
            return max(abs(one - other) for one, other in zip(now.data, with_agenda.data)) <= 8

        for shown in ("false", "true"):
            self.pointer.click(300, 600, button=0x111)
            self.pause(0.4)
            for _ in range(5):
                self.press("up")  # From the last line.
            self.press("enter")
            wait_for(lambda: f"Agenda={shown}" in self.scene.preferences.read_text() or shown == "true"
                     and "Agenda=false" not in self.scene.preferences.read_text(), f"Agenda={shown}", 5)
            wait_for(lambda: is_there() == (shown == "true"),
                     f"the agenda, {shown}", 5)
        self.assertEqual(self.complaints(), [])

    def test_flood(self):
        """A thousand at once, each with a long text (R7)."""
        scene = self.open(services=False)
        self.tell("Antes", "Um aviso comum")
        self.check_cards()
        status = Path(f"/proc/{scene.shell_pid()}/status")

        def memory():
            return int(status.read_text().split("VmRSS:")[1].split()[0]) / 1024
        before = memory()
        self.assertEqual(self.run_program("flood", 1000).wait(60), 0)
        self.assertTrue(self.cards())
        self.capture("notices-flood")
        wait_for(lambda: len(self.stored()) == 60 and self.stored()[0] == "Aviso 999", "the last 60", 10)
        self.assertLess(self.file.stat().st_size, 1024 * 1024)
        # Mostly what the bus kept meanwhile: another thousand adds nothing.
        self.assertLess(memory() - before, 150)
        # The shell still answers at once.
        self.closed = len(scene.surfaces())
        self.open_calendar()
        self.press("escape")
        self.check_closed()
        self.assertEqual(self.complaints(), [])

    def test_another_server(self):
        """The name belongs to who has it, and the panel says so (R12)."""
        scene = self.open(services=False, appearance={"Motion": False})
        scene.kill_shell()
        got = self.session.home / "got"
        self.run_program("serve", got)
        wait_for(got.exists, "the other server", 10)
        scene.open()
        self.pause(0.5)
        self.closed = len(scene.surfaces())
        self.tell("Para o outro")
        wait_for(lambda: got.read_text() == "Para o outro\n", "the notice in the other server", 5)
        self.pause(0.5)
        self.assertFalse(self.cards())
        self.open_calendar()
        self.capture("notices-other-server")
        self.assertEqual(self.stored(), [])

    def test_network_that_asks_for_entry(self):
        """One card, and it leaves when the network lets everything through (R10)."""
        self.open(system=("network",))
        self.services.tell("network", "save", "Convidados", "WPA2")
        self.services.tell("network", "page")
        self.services.tell("network", "join", "Convidados")
        self.check_cards()
        self.capture("notices-network")
        self.check_stored("Entrar na rede")
        self.services.tell("network", "entered")
        self.check_cards(False)
        self.check_stored()
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
