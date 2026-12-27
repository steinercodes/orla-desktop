"""A real program of GTK with a window that asks for a file. Usage: chooser_program.py REPORT open|save FOLDER [DELAY]

It asks DELAY milliseconds after its window is there."""

from pathlib import Path
import sys

import gi

gi.require_version("Gtk", "4.0")
from gi.repository import Gio, GLib, Gtk  # noqa: E402

REPORT, KIND, FOLDER = Path(sys.argv[1]), sys.argv[2], sys.argv[3]
DELAY = int(sys.argv[4]) if len(sys.argv) > 4 else 600


def main():
    application = Gtk.Application(application_id="org.example.Chooser")

    def activate(_):
        window = Gtk.ApplicationWindow(application=application, title="Asks", default_width=500, default_height=360)
        texts = Gtk.FileFilter(name="Textos")
        texts.add_mime_type("text/plain")
        filters = Gio.ListStore.new(Gtk.FileFilter)
        filters.append(texts)
        dialog = Gtk.FileDialog(title="Um arquivo", filters=filters, initial_folder=Gio.File.new_for_path(FOLDER),
                                initial_name="novo.txt" if KIND == "save" else None)

        def finished(_, result):
            try:
                file = dialog.save_finish(result) if KIND == "save" else dialog.open_finish(result)
                REPORT.write_text(file.get_path())
            except GLib.Error as problem:
                REPORT.write_text(f"nothing: {problem.message}")

        def ask():
            (dialog.save if KIND == "save" else dialog.open)(window, None, finished)

        window.present()
        # Once it is on the screen.
        GLib.timeout_add(DELAY, ask)
    application.connect("activate", activate)
    application.run([])


main()
