"""A test stand-in for logind on the laboratory's own system bus: it only records what the locker asks for."""

import os
from pathlib import Path
import subprocess
import threading

import gi

gi.require_version("Gio", "2.0")
from gi.repository import Gio, GLib  # noqa: E402

BUS_SOCKET = Path("/run/dbus/system_bus_socket")
BUS_CONFIG = """<busconfig>
  <type>custom</type>
  <listen>unix:path=/run/dbus/system_bus_socket</listen>
  <auth>EXTERNAL</auth>
  <policy context="default">
    <allow send_destination="*" eavesdrop="true"/>
    <allow eavesdrop="true"/>
    <allow own="*"/>
  </policy>
</busconfig>
"""
NAME = "org.freedesktop.login1"
MANAGER_PATH, SESSION_PATH = "/org/freedesktop/login1", "/org/freedesktop/login1/session/lab"
INTERFACES = Gio.DBusNodeInfo.new_for_xml("""<node>
  <interface name="org.freedesktop.login1.Manager">
    <method name="GetSession"><arg type="s" direction="in"/><arg type="o" direction="out"/></method>
    <method name="Inhibit">
      <arg type="s" direction="in"/><arg type="s" direction="in"/>
      <arg type="s" direction="in"/><arg type="s" direction="in"/><arg type="h" direction="out"/>
    </method>
    <signal name="PrepareForSleep"><arg type="b"/></signal>
  </interface>
  <interface name="org.freedesktop.login1.Session">
    <method name="SetLockedHint"><arg type="b" direction="in"/></method>
    <signal name="Lock"/>
    <signal name="Unlock"/>
    <property name="LockedHint" type="b" access="read"/>
  </interface>
</node>""")


class FakeLogind:
    def __init__(self, locked=False):
        self.locked = locked
        self.hints = []
        self.inhibitors = []  # Our ends of the pipes. The other end closes when the locker allows the suspension.
        BUS_SOCKET.unlink(missing_ok=True)
        config = Path("/tmp/system-bus.conf")
        config.write_text(BUS_CONFIG)
        self.bus = subprocess.Popen(["dbus-daemon", f"--config-file={config}", "--nofork", "--print-address"],
                                    stdout=subprocess.PIPE, text=True)
        address = self.bus.stdout.readline().strip()
        self.context = GLib.MainContext()
        self.loop = GLib.MainLoop(self.context)
        ready = threading.Event()
        self.thread = threading.Thread(target=self._serve, args=(address, ready), daemon=True)
        self.thread.start()
        if not ready.wait(5):
            raise AssertionError("The test logind did not start")

    def _serve(self, address, ready):
        self.context.push_thread_default()
        flags = Gio.DBusConnectionFlags
        self.connection = Gio.DBusConnection.new_for_address_sync(
            address, flags.AUTHENTICATION_CLIENT | flags.MESSAGE_BUS_CONNECTION, None, None)
        for path, interface in ((MANAGER_PATH, INTERFACES.interfaces[0]), (SESSION_PATH, INTERFACES.interfaces[1])):
            self.connection.register_object(path, interface, self._called, self._read, None)
        self.connection.call_sync("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
                                  "RequestName", GLib.Variant("(su)", (NAME, 0)), None, 0, 5000, None)
        ready.set()
        self.loop.run()

    def _read(self, connection, sender, path, interface, name):
        return GLib.Variant("b", self.locked)

    def _called(self, connection, sender, path, interface, method, parameters, invocation):
        if method == "GetSession":
            invocation.return_value(GLib.Variant("(o)", (SESSION_PATH,)))
        elif method == "SetLockedHint":
            self.locked = parameters.unpack()[0]
            self.hints.append(self.locked)
            invocation.return_value(None)
        else:
            ours, theirs = os.pipe()
            descriptors = Gio.UnixFDList.new()
            index = descriptors.append(theirs)
            os.close(theirs)
            os.set_blocking(ours, False)
            self.inhibitors.append(ours)
            invocation.return_value_with_unix_fd_list(GLib.Variant("(h)", (index,)), descriptors)

    def is_suspension_delayed(self):
        """True while the locker still holds the inhibitor it asked for."""
        for descriptor in self.inhibitors:
            try:
                os.read(descriptor, 1)
            except BlockingIOError:
                return True
        return False

    def signal(self, name):
        """Lock or Unlock, as sent by "loginctl lock-session" and "unlock-session"."""
        self._emit(SESSION_PATH, "org.freedesktop.login1.Session", name, None)

    def prepare_for_sleep(self, starting):
        self._emit(MANAGER_PATH, "org.freedesktop.login1.Manager", "PrepareForSleep", GLib.Variant("(b)", (starting,)))

    def _emit(self, path, interface, name, value):
        self.connection.emit_signal(None, path, interface, name, value)
        self.connection.flush_sync(None)

    def close(self):
        self.context.invoke_full(GLib.PRIORITY_DEFAULT, self.loop.quit)
        self.thread.join(5)
        self.connection.close_sync(None)
        self.bus.terminate()
        self.bus.wait(5)
        self.bus.stdout.close()
        for descriptor in self.inhibitors:
            os.close(descriptor)
