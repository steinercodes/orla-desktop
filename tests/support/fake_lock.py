"""An invented lock of the compositor, with only what Orla uses of it. It locks nothing: it says that it did.

Run as a program, it stays on the bus of the session, and obeys the lines of its input until that ends: "unlock", "refuse",
"slow MILLISECONDS", "deaf", where it never says that it locked, "stop" and "start". It writes what it was asked for, also by
those that want the monitors on, and then "obeyed" for each line, one JSON list in each line.
"""

import json
import os
import sys

from gi.repository import Gio, GLib

from fake_objects import FakeError, FakeObjects

PATH = "/ScreenSaver"


class FakeLock(FakeObjects):
    name = "org.kde.screensaver"
    root = PATH
    interfaces = {
        "org.freedesktop.ScreenSaver": {"methods": {"Lock": ((), ()), "GetActive": ((), ("b",)),
                                                    "Inhibit": (("s", "s"), ("u",)), "UnInhibit": (("u",), ())}},
        "org.kde.screensaver": {"methods": {"configure": ((), ())}},
    }

    def __init__(self, connection, report):
        super().__init__(connection)
        self.report = report
        self.active = False
        self.refuses = self.deaf = False
        self.wait = 0
        self.requests = 0
        self.add(PATH, ScreenSaver={}, screensaver={})
        # The lock has both names, and the programs ask the one that every desktop has.
        Gio.bus_own_name_on_connection(connection, "org.freedesktop.ScreenSaver", Gio.BusNameOwnerFlags.NONE, None, None)

    def set_active(self, active):
        if self.active != active:
            self.active = active
            self.emit(PATH, "org.freedesktop.ScreenSaver", "ActiveChanged", GLib.Variant("(b)", (active,)))
        return GLib.SOURCE_REMOVE

    def org_freedesktop_ScreenSaver_GetActive(self, *_, **_from):
        return (self.active,)

    def org_freedesktop_ScreenSaver_Lock(self, *_, **_from):
        self.report("lock")
        if self.refuses:
            raise FakeError("org.freedesktop.DBus.Error.Failed")
        if not self.deaf:
            GLib.timeout_add(self.wait, self.set_active, True)

    def org_freedesktop_ScreenSaver_Inhibit(self, _path, program, reason, **_from):
        self.requests += 1
        self.report("inhibit", program, reason)
        return (self.requests,)

    def org_freedesktop_ScreenSaver_UnInhibit(self, *_, **_from):
        self.report("release")

    def screensaver_configure(self, *_, **_from):
        self.report("configure")

    def obey(self, order, *arguments):
        match order:
            case "unlock":
                self.set_active(False)
            case "refuse":
                self.refuses = True
            case "slow":
                self.wait = int(arguments[0])
            case "deaf":
                self.deaf = True
            case _:
                raise ValueError(order)


def main():
    def begin():
        flags = Gio.DBusConnectionFlags.AUTHENTICATION_CLIENT | Gio.DBusConnectionFlags.MESSAGE_BUS_CONNECTION
        connection = Gio.DBusConnection.new_for_address_sync(os.environ["DBUS_SESSION_BUS_ADDRESS"], flags, None, None)
        return FakeLock(connection, lambda *what: write(*what))

    def write(*what):
        print(json.dumps(what), flush=True)

    def hear(channel, _condition):
        nonlocal lock
        line = channel.readline()
        if not line:
            loop.quit()
            return False
        order = line.split()
        if order == ["stop"]:
            lock.connection.close_sync()
        elif order == ["start"]:
            lock = begin()
        else:
            lock.obey(*order)
        write("obeyed")
        return True

    loop = GLib.MainLoop()
    lock = begin()
    GLib.io_add_watch(sys.stdin, GLib.IOCondition.IN | GLib.IOCondition.HUP, hear)
    write("ready")
    loop.run()


if __name__ == "__main__":
    main()
