"""Invented services of the system for the tests, on the bus of DBUS_SYSTEM_BUS_ADDRESS, or of the session without it.

Usage: fake_system.py SERVICE...

A service is "network", "wifi", "cable", "bluetooth", "power", "plugged", "discs", "lock", "permissions", "accounts",
"people", "hostname" or "gdm"; "network" is wifi and cable, "plugged" is power without a battery, and "people" is the accounts
as the login screen sees them. It writes "ready", and then what programs ask from each service, one JSON list in each line. A line of its input is an order: the name of a service and what its "obey" takes, separated by tabs.
"stop" ends the service, and "start" begins a new one.
"""

import json
import os
import signal
import sys
import traceback

from gi.repository import Gio, GLib

from fake_accounts import FakeAccounts, FakeGdm, FakeHost, FakePeople
from fake_bluetooth import FakeBluetooth
from fake_discs import FakeDiscs
from fake_lock import FakeLock
from fake_network import FakeNetwork
from fake_permissions import FakePermissions
from fake_power import FakePower


def connect():
    address = os.environ.get("DBUS_SYSTEM_BUS_ADDRESS") or os.environ["DBUS_SESSION_BUS_ADDRESS"]
    flags = Gio.DBusConnectionFlags.AUTHENTICATION_CLIENT | Gio.DBusConnectionFlags.MESSAGE_BUS_CONNECTION
    return Gio.DBusConnection.new_for_address_sync(address, flags, None, None)


def begin_network(parts):
    def begin(connection, report):
        network = FakeNetwork(connection, report)
        if "wifi" in parts:
            network.add_wifi()
        if "cable" in parts:
            network.add_cable()
        return network
    return begin


class FakeSystem:
    def __init__(self, names):
        network = {"wifi", "cable"} if "network" in names else {"wifi", "cable"} & set(names)
        self.makers = {"network": begin_network(network)} if network else {}
        for name, maker in {"bluetooth": FakeBluetooth, "discs": FakeDiscs, "lock": FakeLock,
                            "permissions": FakePermissions, "accounts": FakeAccounts, "people": FakePeople,
                            "hostname": FakeHost, "gdm": FakeGdm}.items():
            if name in names:
                self.makers[name] = maker
        if {"power", "plugged"} & set(names):
            self.makers["power"] = lambda connection, report: FakePower(connection, report, battery="power" in names)
        self.services = {}
        self.connections = {}
        for name in self.makers:
            self.start(name)

    def start(self, name):
        # Each one with a connection of its own, as in the system.
        self.connections[name] = connect()
        self.services[name] = self.makers[name](self.connections[name], lambda *what: self.report(name, *what))

    def stop(self, name):
        self.connections.pop(name).close_sync()
        service = self.services.pop(name)
        # Some of them have files.
        if hasattr(service, "close"):
            service.close()

    def close(self):
        for name in list(self.services):
            self.stop(name)

    @staticmethod
    def report(*what):
        print(json.dumps(what, ensure_ascii=False), flush=True)

    def obey(self, line):
        name, order, *arguments = line.split("\t")
        if order in ("start", "stop"):
            getattr(self, order)(name)
        else:
            self.services[name].obey(order, *arguments)


def main():
    system = FakeSystem(sys.argv[1:])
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
        try:
            for line in lines:
                system.obey(line.decode())
                # Whoever gave the order goes on only now, because a program asks by another way, which may be faster.
                system.report("obeyed")
        except Exception:
            # The loop would go on without reading anything more.
            traceback.print_exc()
            os._exit(1)
        return True
    GLib.io_add_watch(sys.stdin.fileno(), GLib.IO_IN | GLib.IO_HUP, read)
    # Also then it takes its folders away.
    GLib.unix_signal_add(GLib.PRIORITY_HIGH, signal.SIGTERM, loop.quit)
    system.report("ready")
    try:
        loop.run()
    finally:
        system.close()


if __name__ == "__main__":
    main()
