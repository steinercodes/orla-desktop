"""A program that plays, for the tests: it follows MPRIS, and it is moved by the lines of its input.

    fake_player.py NAME [IDENTITY [DESKTOP ENTRY]]

"set KEY JSON" changes a property of the player, and "title TEXT" or "artist TEXT" what is playing. "leave" ends it. It writes
each command that it gets from other programs.
"""

import json
import os
import sys

from gi.repository import Gio, GLib

PATH = "/org/mpris/MediaPlayer2"
ROOT = "org.mpris.MediaPlayer2"
PLAYER = "org.mpris.MediaPlayer2.Player"
DESCRIPTION = f"""
<node>
  <interface name="{ROOT}">
    <method name="Raise"/><method name="Quit"/>
    <property name="CanRaise" type="b" access="read"/><property name="Identity" type="s" access="read"/>
    <property name="DesktopEntry" type="s" access="read"/>
  </interface>
  <interface name="{PLAYER}">
    <method name="Next"/><method name="Previous"/><method name="PlayPause"/><method name="Play"/><method name="Pause"/>
    <method name="Stop"/>
    <property name="PlaybackStatus" type="s" access="read"/><property name="Metadata" type="a{{sv}}" access="read"/>
    <property name="CanGoNext" type="b" access="read"/><property name="CanGoPrevious" type="b" access="read"/>
    <property name="CanPlay" type="b" access="read"/><property name="CanPause" type="b" access="read"/>
  </interface>
</node>"""


class FakePlayer:
    def __init__(self, name, identity, entry):
        self.track = {"xesam:title": "", "xesam:artist": []}
        self.values = {
            ROOT: {"CanRaise": True, "Identity": identity, "DesktopEntry": entry},
            PLAYER: {"PlaybackStatus": "Stopped", "CanGoNext": True, "CanGoPrevious": True, "CanPlay": True, "CanPause": True},
        }
        self.bus = Gio.bus_get_sync(Gio.BusType.SESSION)
        for interface in Gio.DBusNodeInfo.new_for_xml(DESCRIPTION).interfaces:
            self.bus.register_object(PATH, interface, self.call, self.read, None)
        Gio.bus_own_name_on_connection(self.bus, f"{ROOT}.{name}", Gio.BusNameOwnerFlags.NONE,
                                       lambda *_: print("ready", flush=True), None)

    def variant(self, interface, key):
        if key == "Metadata":
            return GLib.Variant("a{sv}", {"xesam:title": GLib.Variant("s", self.track["xesam:title"]),
                                          "xesam:artist": GLib.Variant("as", self.track["xesam:artist"])})
        value = self.values[interface][key]
        return GLib.Variant("b" if isinstance(value, bool) else "s", value)

    def read(self, _bus, _sender, _path, interface, key):
        return self.variant(interface, key)

    def call(self, _bus, _sender, _path, _interface, method, _arguments, invocation):
        print(method, flush=True)
        if method == "PlayPause":
            self.change("PlaybackStatus", "Paused" if self.values[PLAYER]["PlaybackStatus"] == "Playing" else "Playing")
        elif method in ("Pause", "Stop"):
            self.change("PlaybackStatus", "Paused" if method == "Pause" else "Stopped")
        invocation.return_value(None)

    def change(self, key, value=None):
        if value is not None:
            self.values[PLAYER][key] = value
        changed = GLib.Variant("(sa{sv}as)", (PLAYER, {key: self.variant(PLAYER, key)}, []))
        self.bus.emit_signal(None, PATH, "org.freedesktop.DBus.Properties", "PropertiesChanged", changed)

    def obey(self, line):
        command, _, rest = line.strip().partition(" ")
        if command == "leave":
            sys.exit()
        if command == "set":
            key, _, value = rest.partition(" ")
            self.change(key, json.loads(value))
        elif command == "title":
            self.track["xesam:title"] = rest
            self.change("Metadata")
        elif command == "artist":
            self.track["xesam:artist"] = [rest] if rest else []
            self.change("Metadata")


def main():
    player = FakePlayer(*(sys.argv[1:] + ["Tocador simulado", ""][len(sys.argv) - 2:]))
    loop = GLib.MainLoop()

    pending = b""

    def read(descriptor, _condition):
        nonlocal pending
        data = os.read(descriptor, 65536)
        *lines, pending = (pending + data).split(b"\n")
        for line in lines:
            player.obey(line.decode())
        if not data:
            loop.quit()
        return bool(data)

    GLib.io_add_watch(sys.stdin.fileno(), GLib.IO_IN | GLib.IO_HUP, read)
    loop.run()


if __name__ == "__main__":
    main()
