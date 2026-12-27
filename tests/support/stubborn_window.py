"""A window that does not close, as one that asks what to do with a document, for the tests."""

import gi

gi.require_version("Gtk", "4.0")
from gi.repository import Gtk  # noqa: E402


def activate(application):
    window = Gtk.ApplicationWindow(application=application, title="Sem salvar", default_width=400, default_height=200)
    window.connect("close-request", lambda _: True)
    window.present()


application = Gtk.Application(application_id="org.example.Stubborn")
application.connect("activate", activate)
application.run([])
