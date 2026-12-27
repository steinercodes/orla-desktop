#!/usr/bin/env python3
"""A program without a window, with StatusNotifierItem and com.canonical.dbusmenu, as many real ones are.

It writes what it was asked for, one JSON list in each line. The first argument is what kind of program it is:

usual       with a picture, a menu with another one inside, and something to do with a click
menu        only with a menu, and without saying so
hostile     with a menu, texts and pictures that nobody should believe
endless     with a menu inside of itself, and that never stops telling that something changed
silent      that never answers
busy        that only answers after longer than anybody waits for it, as a large one while the session starts
named       with nothing until it gets a name in the bus only for this
"""

import json
import os
import sys
import time

from gi.repository import Gio, GLib

ITEM = """<node><interface name='org.kde.StatusNotifierItem'>
<property name='Id' type='s' access='read'/><property name='Title' type='s' access='read'/>
<property name='Status' type='s' access='read'/><property name='Category' type='s' access='read'/>
<property name='IconName' type='s' access='read'/><property name='IconThemePath' type='s' access='read'/>
<property name='IconPixmap' type='a(iiay)' access='read'/><property name='ToolTip' type='(sa(iiay)ss)' access='read'/>
<property name='Menu' type='o' access='read'/><property name='ItemIsMenu' type='b' access='read'/>
{methods}
<signal name='NewIcon'/><signal name='NewTitle'/><signal name='NewStatus'><arg type='s'/></signal>
</interface></node>"""
ACTIVATE = ("<method name='Activate'><arg type='i' direction='in'/><arg type='i' direction='in'/></method>"
            "<method name='ProvideXdgActivationToken'><arg type='s' direction='in'/></method>")
MENU = """<node><interface name='com.canonical.dbusmenu'>
<method name='AboutToShow'><arg type='i' direction='in'/><arg type='b' direction='out'/></method>
<method name='GetLayout'><arg type='i' direction='in'/><arg type='i' direction='in'/><arg type='as' direction='in'/>
<arg type='u' direction='out'/><arg type='(ia{sv}av)' direction='out'/></method>
<method name='Event'><arg type='i' direction='in'/><arg type='s' direction='in'/><arg type='v' direction='in'/>
<arg type='u' direction='in'/></method></interface></node>"""
SUBMENU = {"children-display": "submenu"}
SEPARATOR = {"type": "separator"}


def picture(side, color):
    """All of one color, as ARGB."""
    return (side, side, bytes(color) * side * side)


class Program:
    def __init__(self, kind):
        self.kind = kind
        self.bus = Gio.bus_get_sync(Gio.BusType.SESSION)
        self.values = {
            "Id": ("s", "orla_test_item_1"), "Title": ("s", "Barco de teste"), "Status": ("s", "Active"),
            "Category": ("s", "ApplicationStatus"), "IconName": ("s", ""), "IconThemePath": ("s", ""),
            "IconPixmap": ("a(iiay)", [picture(16, (255, 255, 0, 0)), picture(64, (255, 250, 250, 250))]),
            "ToolTip": ("(sa(iiay)ss)", ("", [], "Barco", "Tudo <b>em dia</b>")), "Menu": ("o", "/Menu"), "ItemIsMenu": ("b", False)}
        # By number: its properties and the numbers inside of it.
        self.lines = {
            0: ({}, [1, 2, 3, 4, 5, 6]), 1: ({"label": "_Abrir o barco"}, []), 2: (SEPARATOR, []),
            3: ({"label": "Sincronizar", "toggle-type": "checkmark", "toggle-state": 1}, []),
            4: ({"label": "Velocidade"} | SUBMENU, [41, 42]), 5: ({"label": "Escondido", "visible": False}, []),
            6: ({"label": "Sair", "enabled": False}, []),
            41: ({"label": "Devagar", "toggle-type": "radio", "toggle-state": 0}, []),
            42: ({"label": "De__pressa", "toggle-type": "radio", "toggle-state": 1}, [])}
        getattr(self, kind)()
        menu = Gio.DBusNodeInfo.new_for_xml(MENU).interfaces[0]
        self.show_at("/StatusNotifierItem")
        self.bus.register_object("/Menu", menu, self.menu_called, None, None)
        self.report("ready", os.getpid())
        if kind != "named":
            self.announce()

    def show_at(self, path):
        item = Gio.DBusNodeInfo.new_for_xml(ITEM.format(methods="" if self.kind == "menu" else ACTIVATE)).interfaces[0]
        self.item = self.bus.register_object(path, item, self.item_called, self.read, None)

    def named(self):
        pass

    def usual(self):
        pass

    def menu(self):
        self.values["Title"] = ("s", "")
        self.values["ToolTip"] = ("(sa(iiay)ss)", ("", [], "", ""))

    def silent(self):
        pass

    def busy(self):
        GLib.idle_add(lambda: time.sleep(6))

    def hostile(self):
        self.values["Title"] = ("s", "Linha\n\u202eoutra " + "x" * 100_000)
        # Fewer bytes than it says, without a size, and one that is larger than any screen.
        self.values["IconPixmap"] = ("a(iiay)", [(64, 64, b"abc"), (-1, 5, b""), (100_000, 100_000, b"\0" * 64)])
        self.values["IconName"] = ("s", "/dev/zero")
        self.values["IconThemePath"] = ("s", "/dev")
        self.lines[0] = ({}, list(range(1000, 3000)))
        self.lines |= {number: ({"label": "Linha " + "y" * 1000}, []) for number in range(1000, 3000)}

    def endless(self):
        self.lines[0] = ({}, [7])
        self.lines[7] = ({"label": "Mais fundo"} | SUBMENU, [7])

    def announce(self, name="/StatusNotifierItem"):
        self.bus.call("org.kde.StatusNotifierWatcher", "/StatusNotifierWatcher", "org.kde.StatusNotifierWatcher",
                      "RegisterStatusNotifierItem", GLib.Variant("(s)", (name,)), None, Gio.DBusCallFlags.NONE, 5000,
                      None, lambda bus, result: self.report("announced", self.worked(bus, result)))

    @staticmethod
    def worked(bus, result):
        try:
            bus.call_finish(result)
            return True
        except GLib.Error:
            return False

    @staticmethod
    def report(*what):
        print(json.dumps(what, ensure_ascii=False), flush=True)

    def read(self, _bus, _sender, _path, _interface, name):
        return GLib.Variant(*self.values[name])

    def item_called(self, _bus, _sender, _path, _interface, method, arguments, invocation):
        self.report(method, *arguments.unpack())
        invocation.return_value(None)

    def layout(self, number, inside=True):
        values, children = self.lines[number]
        properties = {name: GLib.Variant("b" if isinstance(value, bool) else "i" if isinstance(value, int) else "s", value)
                      for name, value in values.items()}
        return GLib.Variant("(ia{sv}av)", (number, properties, [self.layout(child, False) for child in children] if inside else []))

    def menu_called(self, _bus, _sender, _path, _interface, method, arguments, invocation):
        match method:
            case "AboutToShow":
                invocation.return_value(GLib.Variant("(b)", (False,)))
            case "GetLayout":
                invocation.return_value(GLib.Variant.new_tuple(GLib.Variant("u", 1), self.layout(arguments.unpack()[0])))
            case "Event":
                number, event, *_ = arguments.unpack()
                self.report("event", number, event)
                invocation.return_value(None)

    def change(self, line):
        """A line of its input is a property and its new text. "announce" is for a new list of programs, "leave" takes the
        item away while the program goes on, and "again" brings one at another place. With "named", it has a name in the
        bus that "unnamed" gives back."""
        match line:
            case "announce":
                self.announce()
                return
            case "leave":
                self.bus.unregister_object(self.item)
                return
            case "again":
                self.show_at("/StatusNotifierItem/2")
                self.announce("/StatusNotifierItem/2")
                return
            case "named":
                self.name = Gio.bus_own_name_on_connection(self.bus, "org.kde.StatusNotifierItem-1-1", Gio.BusNameOwnerFlags.NONE,
                                                           lambda *_: self.announce("org.kde.StatusNotifierItem-1-1"), None)
                return
            case "unnamed":
                Gio.bus_unown_name(self.name)
                return
        name, _, text = line.partition(" ")
        self.values[name] = ("s", text)
        self.bus.emit_signal(None, "/StatusNotifierItem", "org.kde.StatusNotifierItem", "New" + name,
                             GLib.Variant("(s)", (text,)) if name == "Status" else None)

    def flood(self):
        for _ in range(50):
            self.bus.emit_signal(None, "/StatusNotifierItem", "org.kde.StatusNotifierItem", "NewTitle", None)
        return True


def main():
    program = Program(sys.argv[1])
    loop = GLib.MainLoop()
    rest = b""

    def read(source, _condition):
        # Without the buffer of Python, where a second line would wait for a third one.
        nonlocal rest
        news = os.read(source, 65536)
        if not news:
            loop.quit()
            return False
        *lines, rest = (rest + news).split(b"\n")
        for line in lines:
            program.change(line.decode())
        return True
    GLib.io_add_watch(sys.stdin.fileno(), GLib.IO_IN | GLib.IO_HUP, read)
    if program.kind == "endless":
        GLib.timeout_add(20, program.flood)
    if program.kind == "silent":
        # It is there, and takes nothing out of its connection.
        GLib.timeout_add(300, lambda: sys.stdin.read() and False)
    loop.run()


if __name__ == "__main__":
    main()
