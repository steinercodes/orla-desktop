#!/usr/bin/env python3
"""Specs 0009 and 0027: opening and saving files through the window of Orla, inside the nested session. Those of GTK and KDE,
when they are installed, pass the same tests, but only a person runs them."""

import os
from pathlib import Path
import time
import unittest
from urllib.parse import unquote, urlparse

from gi.repository import GLib

from portal_client import ACCEPTED, CANCELLED, FAILED, folder
from portal_scene import PortalScene, ROOT
from sandbox import SandboxedApp

NAMES = ("alpha.txt", "beta.txt", "gamma.txt")
SANDBOXED = "org.orla.TestSandbox"


def paths(result):
    return [Path(unquote(urlparse(uri).path)) for uri in result["uris"]]


class FileTests:
    """Shared by all of them, which differ in where things are and in how a name is typed."""

    next_key = "down"

    def setUp(self):
        self.scene = PortalScene({"FileChooser": self.backend})
        self.addCleanup(self.scene.close)
        self.files = self.scene.files
        for name in NAMES:
            (self.files / name).write_text(f"content of {name}")
        (self.files / "inner").mkdir()
        self.here = {"current_folder": folder(self.files)}

    def dialog(self, title):
        window = self.scene.until(
            lambda: [w for w in self.scene.windows(self.resource_class) if w["caption"].endswith(title)], title)[0]
        self.scene.capture()  # Returns only when the content no longer changes.
        time.sleep(0.7)  # Before that, the one of Orla takes no answer.
        return window

    def confirm(self):
        self.scene.capture()  # The buttons follow the typed name with a short delay.
        self.scene.keyboard.press("enter")

    def click(self, window, position):
        """Negative numbers count from the right and bottom edges."""
        x, y = (at if at >= 0 else window[size] + at for at, size in zip(position, ("width", "height")))
        self.scene.pointer.click(window["x"] + x, window["y"] + y)

    def test_opens_exactly_the_chosen_file(self):
        request = self.scene.client.open_file("Open one", **self.here)
        self.dialog("Open one")
        self.type_name("beta.txt")
        self.confirm()
        code, result = request.wait()
        self.assertEqual((code, paths(result)), (ACCEPTED, [self.files / "beta.txt"]))
        self.assertEqual(paths(result)[0].read_text(), "content of beta.txt")

    def test_opens_several_files_chosen_with_the_mouse(self):
        request = self.scene.client.open_file("Open several", multiple=GLib.Variant("b", True), **self.here)
        window = self.dialog("Open several")
        self.click(window, self.alpha)
        self.scene.keyboard.press("shift", self.next_key)
        self.click(window, self.accept)
        code, result = request.wait()
        self.assertEqual((code, sorted(paths(result))),
                         (ACCEPTED, [self.files / "alpha.txt", self.files / "beta.txt"]))

    def test_opens_a_folder(self):
        request = self.scene.client.open_file("Open folder", directory=GLib.Variant("b", True), **self.here)
        window = self.dialog("Open folder")
        self.click(window, self.only_folder)
        self.click(window, self.accept_folder)
        code, result = request.wait()
        self.assertEqual((code, paths(result)), (ACCEPTED, [self.files / "inner"]))

    def test_saves_with_the_proposed_name(self):
        request = self.scene.client.save_file("Save one", current_name=GLib.Variant("s", "draft.txt"), **self.here)
        self.dialog("Save one")
        self.confirm()
        code, result = request.wait()
        self.assertEqual((code, paths(result)), (ACCEPTED, [self.files / "draft.txt"]))

    def test_cancelling_returns_no_file(self):
        for start in (self.scene.client.open_file, self.scene.client.save_file):
            request = start("Cancelled", **self.here)
            self.dialog("Cancelled")
            self.scene.keyboard.press("escape")
            code, result = request.wait()
            self.assertNotEqual(code, ACCEPTED)
            self.assertEqual(result.get("uris", []), [])
            self.scene.until(lambda: not self.scene.windows(self.resource_class), "the dialog to close")

    def test_sandboxed_application_reaches_only_the_chosen_file(self):
        (self.files / "neighbour.txt").write_text("private")
        application = SandboxedApp(self.scene, SANDBOXED, "open", str(self.files))
        self.addCleanup(application.close)
        self.dialog("Sandboxed open")
        self.type_name("alpha.txt")
        self.confirm()
        report = application.report()
        self.assertEqual((report["code"], report["content"]), (ACCEPTED, "content of alpha.txt"))
        self.assertTrue(report["uris"][0].startswith((self.scene.runtime.path / "doc").as_uri()))
        self.assertEqual(report["beside"], ["alpha.txt"])
        self.assertEqual(report["neighbour"], "FileNotFoundError")
        self.assertEqual(report["real_folder"], "FileNotFoundError")
        self.assertEqual(len(report["documents"]), 1)

    def test_sandboxed_application_saves_into_the_real_folder(self):
        application = SandboxedApp(self.scene, SANDBOXED, "save", str(self.files))
        self.addCleanup(application.close)
        self.dialog("Sandboxed save")
        self.scene.keyboard.press("ctrl", "a")
        self.scene.keyboard.type("report.txt")
        self.confirm()
        report = application.report()
        self.assertEqual(report["code"], ACCEPTED)
        self.assertEqual((self.files / "report.txt").read_text(), "written in the sandbox")
        self.assertEqual((report["neighbour"], report["real_folder"]), ("FileNotFoundError",) * 2)


class OrlaFilesTest(FileTests, unittest.TestCase):
    """Besides of what every one does: over the window that asks, and without believing what a program says."""

    backend, resource_class = "orla", "orla-portal"
    # The second one of the grid, after the folder.
    alpha, accept = (345, 140), (-60, -34)
    only_folder, accept_folder = (270, 140), (-60, -34)
    next_key = "right"

    def type_name(self, name):
        self.scene.keyboard.press("ctrl", "l")
        self.scene.keyboard.type(name)

    def gone(self):
        self.scene.until(lambda: not self.scene.windows(self.resource_class), "the window to close")

    def test_says_who_asks(self):
        """With the name that the system has, before anything that the application writes."""
        self.scene.install_entry(SANDBOXED, "Leitor de textos")
        self.scene.services.stop("orla")
        self.scene.services.start_backend("orla")
        application = SandboxedApp(self.scene, SANDBOXED, "open", str(self.files))
        self.addCleanup(application.close)
        window = self.dialog("Sandboxed open")
        self.assertEqual(window["caption"], "Leitor de textos: Sandboxed open")
        self.assertTrue(window["active"])
        self.scene.capture().save(str(self.scene.output("choose-a-file")))
        self.scene.keyboard.press("escape")
        self.assertEqual(application.report()["code"], CANCELLED)

    def test_programs(self):
        """Of GTK and of Qt: over their window, which waits, and what was chosen reaches them."""
        def over(title):
            window = self.dialog(title)
            parent = self.scene.session.evaluate(
                f"(w => w.transientFor ? w.transientFor.caption : null)(workspace.stackingOrder.find(w => w.internalId == '{window['id']}'))")
            self.assertEqual((parent, window["active"]), ("Asks", True))
        report = self.scene.session.home / "report"
        services = self.scene.services
        program = ROOT / "tests/portals/integration/chooser_program.py"
        services.start("gtk-program", "python3", "-W", "ignore", program, report, "open", self.files, GDK_DEBUG="portals")
        over("Um arquivo")
        self.click(self.dialog("Um arquivo"), self.alpha)
        self.scene.keyboard.press("enter")
        self.scene.until(report.exists, "what the program of GTK got")
        self.assertEqual(report.read_text(), str(self.files / "alpha.txt"))
        services.stop("gtk-program")
        self.gone()
        services.start("qt-program", "/usr/lib/qt6/bin/qml", program.with_suffix(".qml"), "--", self.files.as_uri(),
                       QT_QPA_PLATFORMTHEME="xdgdesktopportal")
        over("Alguns arquivos")
        # Only the files of its filter, all at once.
        self.scene.keyboard.press("ctrl", "a")
        self.click(self.dialog("Alguns arquivos"), self.accept)
        chosen = self.scene.until(lambda: [line for line in services.log("qt-program").splitlines() if "chosen" in line],
                                  "what the program of Qt got")[0]
        self.assertEqual([Path(uri).name for uri in chosen.split()[-3:]], list(NAMES))

    def test_belongs_to_the_program(self):
        """For the shell too: the dock does not get another application because of it."""
        self.scene.close()
        self.scene = PortalScene({"FileChooser": self.backend}, shell=True)
        self.addCleanup(self.scene.close)
        program = ROOT / "tests/portals/integration/chooser_program.py"
        # Time to look at the dock before.
        self.scene.services.start("gtk-program", "python3", "-W", "ignore", program, self.scene.session.home / "report", "open",
                                  self.scene.files, "3000", GDK_DEBUG="portals")
        self.scene.until(lambda: any(w["caption"] == "Asks" for w in self.scene.windows("org.example.Chooser")), "the program", 20)
        before = self.scene.capture()
        self.dialog("Um arquivo")
        after = self.scene.capture()
        after.save(str(self.scene.output("over-a-program")))
        # More than what the shadow of the window changes.
        changed = [x for x in range(200, 1240) for y in range(825, 890, 4)
                   if max(abs(a - b) for a, b in zip(before.pixel(x, y), after.pixel(x, y))) > 40]
        self.assertLess(max(changed, default=0) - min(changed, default=0), 60)

    def test_begins_where_it_was(self):
        """The last folder of this application, but not of another one, and not over the folder that it asks for."""
        self.scene.install_entry("org.example.Editor", "Editor")
        self.scene.install_entry("org.example.Other", "Outro")
        (self.files / "inner/deep.txt").write_text("deep")
        first = self.scene.application("org.example.Editor")
        request = first.open_file("First", **self.here)
        self.dialog("First")
        # In two steps, because the key of a slash is not at the same place on every keyboard.
        for name in ("inner", "deep.txt"):
            self.type_name(name)
            self.confirm()
        self.assertEqual(paths(request.wait()[1]), [self.files / "inner/deep.txt"])
        for client, name in ((first, "Second"), (self.scene.application("org.example.Other"), "Third")):
            request = client.save_file(name, current_name=GLib.Variant("s", f"{name}.txt"))
            self.dialog(name)
            self.confirm()
            folder_of = paths(request.wait()[1])[0].parent
            self.assertEqual(folder_of == self.files / "inner", client is first, folder_of)

    def test_save_never_replaces_without_a_yes(self):
        request = self.scene.client.save_file("Save one", current_name=GLib.Variant("s", "beta.txt"), **self.here)
        self.dialog("Save one")
        self.confirm()
        self.scene.capture().save(str(self.scene.output("replace")))
        # The question begins with "Cancel".
        self.scene.keyboard.press("enter")
        time.sleep(0.4)
        self.assertFalse(request.answered())
        self.confirm()
        self.scene.capture()
        self.scene.keyboard.press("tab")
        self.scene.keyboard.press("enter")
        code, result = request.wait()
        self.assertEqual((code, paths(result)), (ACCEPTED, [self.files / "beta.txt"]))
        # It is the application that writes.
        self.assertEqual((self.files / "beta.txt").read_text(), "content of beta.txt")

    def test_saves_several(self):
        names = GLib.Variant("aay", [os.fsencode(name) + b"\0" for name in ("alpha.txt", "new.txt")])
        request = self.scene.client.request("FileChooser", "SaveFiles", "ss", "", "Save all", files=names, **self.here)
        self.dialog("Save all")
        self.confirm()
        code, result = request.wait()
        self.assertEqual((code, paths(result)), (ACCEPTED, [self.files / "alpha 2.txt", self.files / "new.txt"]))

    def test_options_and_filters_come_back(self):
        filters = [("Textos", [(1, "text/plain")]), ("Imagens", [(0, "*.png")])]
        choices = [("code", "Codificação", [("utf8", "UTF-8"), ("latin1", "Latin-1")], "latin1"), ("copy", "Guardar cópia", [], "false")]
        request = self.scene.client.open_file(
            "Options", filters=GLib.Variant("a(sa(us))", filters), current_filter=GLib.Variant("(sa(us))", filters[0]),
            choices=GLib.Variant("a(ssa(ss)s)", choices), **self.here)
        self.dialog("Options")
        self.scene.capture().save(str(self.scene.output("options")))
        self.type_name("beta.txt")
        self.confirm()
        code, result = request.wait()
        self.assertEqual(code, ACCEPTED)
        self.assertEqual(result["current_filter"], filters[0])
        self.assertEqual(result["choices"], [("code", "latin1"), ("copy", "false")])

    def test_ends_with_the_request(self):
        """The application takes it back, or is gone, and its window goes away."""
        request = self.scene.client.open_file("Taken back", **self.here)
        self.dialog("Taken back")
        request.close()
        self.gone()
        application = self.scene.application()
        application.open_file("Gone", **self.here)
        self.dialog("Gone")
        application.close()
        self.gone()
        # The next one is as good as the first.
        request = self.scene.client.open_file("Next", **self.here)
        window = self.dialog("Next")
        self.scene.session.evaluate(
            f"(w => {{ w.closeWindow(); return true }})(workspace.stackingOrder.find(w => w.internalId == '{window['id']}'))")
        code, result = request.wait()
        self.assertEqual((code, result.get("uris", [])), (CANCELLED, []))
        self.assertEqual(self.scene.complaints(), [])

    def test_limits(self):
        """Many at once, and requests that make no sense, by an application that wants to be a nuisance."""
        requests = [self.scene.client.open_file(f"Number {number}", **self.here) for number in range(5)]
        for number in range(3):
            self.dialog(f"Number {number}")
        self.assertEqual([requests[number].wait()[0] for number in (3, 4)], [FAILED, FAILED])
        self.assertEqual(len(self.scene.windows(self.resource_class)), 3)
        for request in requests[:3]:
            request.close()
        self.gone()
        endless = [("*" * 150 + "x", [(0, "*a" * 90)])] * 50
        request = self.scene.client.open_file("T" * 50_000, filters=GLib.Variant("a(sa(us))", endless),
                                              accept_label=GLib.Variant("s", "x" * 50_000), **self.here)
        window = self.scene.until(lambda: self.scene.windows(self.resource_class), "the window")[0]
        self.assertLess(len(window["caption"]), 300)
        self.scene.capture()
        self.scene.keyboard.press("escape")
        self.assertEqual(request.wait()[0], CANCELLED)


class GtkFilesTest(FileTests, unittest.TestCase):
    backend, resource_class = "gtk", "xdg-desktop-portal-gtk"
    alpha, accept = (300, 131), (-56, 22)
    only_folder, accept_folder = (300, 206), (-56, 22)

    def type_name(self, name):
        self.scene.keyboard.press("ctrl", "l")
        self.scene.keyboard.press("ctrl", "a")
        self.scene.keyboard.type(name)


class KdeFilesTest(FileTests, unittest.TestCase):
    backend, resource_class = "kde", "org.freedesktop.impl.portal.desktop.kde"
    alpha, accept = (211, 162), (-139, -22)
    # Folders are chosen in Qt's own dialog when the session does not claim to be KDE.
    only_folder, accept_folder = (166, 110), (-54, -56)

    def type_name(self, name):
        self.scene.keyboard.press("ctrl", "a")
        self.scene.keyboard.type(name)


if __name__ == "__main__":
    unittest.main()
