#!/usr/bin/env python3
"""The part of systemd that a session talks to, invented, on the bus of the test. It writes what it was asked as JSON, also
the units that the bus wants for a name that nobody has yet.

    python3 tests/session/fake_systemd.py [--open]     with another graphical session that is already open
"""

import json
import sys

from gi.repository import Gio, GLib

NAME = "org.freedesktop.systemd1"
MANAGER = Gio.DBusNodeInfo.new_for_xml("""<node><interface name="org.freedesktop.systemd1.Manager">
  <method name="SetEnvironment"><arg type="as" direction="in"/></method>
  <method name="UnsetEnvironment"><arg type="as" direction="in"/></method>
  <method name="StartUnit"><arg type="s" direction="in"/><arg type="s" direction="in"/><arg type="o" direction="out"/></method>
  <method name="StopUnit"><arg type="s" direction="in"/><arg type="s" direction="in"/><arg type="o" direction="out"/></method>
  <method name="GetUnit"><arg type="s" direction="in"/><arg type="o" direction="out"/></method>
</interface></node>""").interfaces[0]
UNIT = Gio.DBusNodeInfo.new_for_xml("""<node><interface name="org.freedesktop.systemd1.Unit">
  <property name="ActiveState" type="s" access="read"/>
</interface></node>""").interfaces[0]
UNIT_PATH = "/org/freedesktop/systemd1/unit/graphical_2dsession_2etarget"


def main():
    is_open = "--open" in sys.argv[1:]
    loop = GLib.MainLoop()

    def report(*what):
        print(json.dumps(what, ensure_ascii=False), flush=True)

    def called(_connection, _sender, _path, _interface, method, arguments, invocation):
        values = arguments.unpack()
        if method == "GetUnit":
            if is_open:
                invocation.return_value(GLib.Variant("(o)", (UNIT_PATH,)))
            else:
                invocation.return_dbus_error(f"{NAME}.NoSuchUnit", "It is not loaded")
            return
        report(method, *values)
        invocation.return_value(GLib.Variant("(o)", (f"/org/freedesktop/systemd1/job/1",)) if method.endswith("Unit") else None)

    def activated(_connection, _sender, _path, _interface, _signal, arguments):
        report("Activate", *arguments.unpack())

    def acquired(connection, _name):
        connection.signal_subscribe("org.freedesktop.DBus", f"{NAME}.Activator", "ActivationRequest", None, None,
                                    Gio.DBusSignalFlags.NONE, activated)
        connection.register_object("/org/freedesktop/systemd1", MANAGER, called, None, None)
        connection.register_object(UNIT_PATH, UNIT, None, lambda *_: GLib.Variant("s", "active"), None)

    Gio.bus_own_name(Gio.BusType.SESSION, NAME, Gio.BusNameOwnerFlags.NONE, acquired, lambda *_: report("ready"),
                     lambda *_: loop.quit())
    loop.run()


if __name__ == "__main__":
    main()
