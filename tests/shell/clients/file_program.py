#!/usr/bin/env python3
"""A program made with GTK that takes files and gives them, by dragging and by the clipboard. For the tests of the files.

Usage: file_program.py REPORT FILE

What it gets is written in REPORT, one line for each time: "drop COPY|MOVE /one /two" or "paste /one". Its window gives
FILE to whoever it is dragged to.
"""

from pathlib import Path
import sys

import gi

gi.require_version("Gtk", "4.0")
from gi.repository import Gdk, Gio, GLib, Gtk  # noqa: E402

REPORT, FILE = Path(sys.argv[1]), Path(sys.argv[2])


def tell(*words):
    with REPORT.open("a") as report:
        print(*words, file=report)


def paths(files):
    return [file.get_path() for file in files.get_files()]


def dropped(target, files, _x, _y):
    action = target.get_current_drop().get_actions()
    tell("drop", "MOVE" if action == Gdk.DragAction.MOVE else "COPY", *paths(files))
    return True


def pasted(clipboard, result):
    try:
        tell("paste", *paths(clipboard.read_value_finish(result)))
    except GLib.Error as problem:
        tell("paste failed:", problem.message)


def pressed(_keys, value, _code, state, window):
    if value == Gdk.KEY_v and state & Gdk.ModifierType.CONTROL_MASK:
        window.get_clipboard().read_value_async(Gdk.FileList, GLib.PRIORITY_DEFAULT, None, pasted)
        return True
    if value in (Gdk.KEY_c, Gdk.KEY_x) and state & Gdk.ModifierType.CONTROL_MASK:
        # As the files of GNOME say that they were cut.
        cut = Gdk.ContentProvider.new_for_bytes("x-special/gnome-copied-files", GLib.Bytes.new(f"cut\n{FILE.as_uri()}".encode()))
        window.get_clipboard().set_content(Gdk.ContentProvider.new_union([cut, content()] if value == Gdk.KEY_x else [content()]))
        return True
    return False


def content():
    return Gdk.ContentProvider.new_for_value(Gdk.FileList.new_from_list([Gio.File.new_for_path(str(FILE))]))


def show(application):
    window = Gtk.ApplicationWindow(application=application, title="Program", default_width=300, default_height=300)
    window.set_child(Gtk.Label(label="Program"))
    target = Gtk.DropTarget.new(Gdk.FileList, Gdk.DragAction.COPY | Gdk.DragAction.MOVE)
    target.connect("drop", dropped)
    window.add_controller(target)
    source = Gtk.DragSource(actions=Gdk.DragAction.COPY)
    source.connect("prepare", lambda *_: content())
    window.add_controller(source)
    keys = Gtk.EventControllerKey()
    keys.connect("key-pressed", pressed, window)
    window.add_controller(keys)
    window.present()


program = Gtk.Application(application_id="org.orla.FileProgram")
program.connect("activate", show)
program.run()
