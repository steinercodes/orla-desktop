"""A window that asks the compositor to keep the screen on, as a player does while a film runs, for the tests."""

import gi

gi.require_version("Gtk", "4.0")
from gi.repository import Gtk  # noqa: E402


def activate(application):
    window = Gtk.ApplicationWindow(application=application, title="Filme", default_width=400, default_height=200)
    window.connect("map", lambda _: application.inhibit(window, Gtk.ApplicationInhibitFlags.IDLE, "Filme"))
    window.present()


application = Gtk.Application(application_id="org.example.Film")
application.connect("activate", activate)
application.run([])
