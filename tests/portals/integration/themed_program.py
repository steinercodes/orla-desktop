"""A real program of GTK and libadwaita, that writes how it looks each time that this changes. Usage: themed_program.py FILE"""

import json
import sys

import gi

gi.require_version("Adw", "1")
from gi.repository import Adw, GLib  # noqa: E402

PROPERTIES = ("dark", "high-contrast", "accent-color-rgba")


def main():
    application = Adw.Application(application_id="org.example.Themed")

    def activate(_):
        style = Adw.StyleManager.get_default()
        window = Adw.ApplicationWindow(application=application, title="Themed", default_width=300, default_height=200)

        def write(*_):
            color = style.get_accent_color_rgba()
            look = {"dark": style.get_dark(), "highContrast": style.get_high_contrast(),
                    "accent": [round(part * 255) for part in (color.red, color.green, color.blue)]}
            GLib.file_set_contents(sys.argv[1], json.dumps(look).encode())
        for name in PROPERTIES:
            style.connect(f"notify::{name}", write)
        write()
        window.present()
    application.connect("activate", activate)
    application.run([])


main()
