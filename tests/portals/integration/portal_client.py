"""A small application's view of the portals, over any session bus address."""

import itertools
import os
import time

import gi

gi.require_version("Gio", "2.0")
from gi.repository import Gio, GLib  # noqa: E402

PORTAL = "org.freedesktop.portal.Desktop"
DESKTOP = "/org/freedesktop/portal/desktop"
ACCEPTED, CANCELLED, FAILED = 0, 1, 2
MONITOR, WINDOW = 1, 2


class Request:
    """One pending question to the user."""

    def __init__(self, bus, path):
        self.bus, self.path, self.reply = bus, path, None
        self.subscription = bus.signal_subscribe(
            PORTAL, "org.freedesktop.portal.Request", "Response", path, None, Gio.DBusSignalFlags.NONE,
            lambda *arguments: setattr(self, "reply", arguments[5].unpack()))

    def answered(self):
        while GLib.MainContext.default().iteration(False):
            pass
        return self.reply is not None

    def wait(self, timeout=20):
        deadline = time.monotonic() + timeout
        while not self.answered():
            if time.monotonic() > deadline:
                raise TimeoutError(f"No answer to {self.path}")
            time.sleep(0.02)
        self.bus.signal_unsubscribe(self.subscription)
        return self.reply

    def close(self):
        """What an application does when it no longer needs the answer."""
        self.bus.call_sync(PORTAL, self.path, "org.freedesktop.portal.Request", "Close", None, None,
                           Gio.DBusCallFlags.NONE, 5000, None)


class PortalClient:
    def __init__(self, address, app_id=None):
        flags = Gio.DBusConnectionFlags
        self.bus = Gio.DBusConnection.new_for_address_sync(
            address, flags.AUTHENTICATION_CLIENT | flags.MESSAGE_BUS_CONNECTION, None, None)
        self.bus.set_exit_on_close(False)
        self.tokens = itertools.count(1)
        self.closed_sessions = []
        self.bus.signal_subscribe(PORTAL, "org.freedesktop.portal.Session", "Closed", None, None,
                                  Gio.DBusSignalFlags.NONE,
                                  lambda *arguments: self.closed_sessions.append(arguments[2]))
        if app_id:
            self.bus.call_sync(PORTAL, DESKTOP, "org.freedesktop.host.portal.Registry", "Register",
                               GLib.Variant("(sa{sv})", (app_id, {})), None, Gio.DBusCallFlags.NONE, 5000, None)

    def request(self, interface, method, signature, *arguments, **options):
        """The path is known beforehand, so the answer cannot arrive before anyone listens."""
        token = f"orla{next(self.tokens)}"
        sender = self.bus.get_unique_name()[1:].replace(".", "_")
        request = Request(self.bus, f"{DESKTOP}/request/{sender}/{token}")
        options["handle_token"] = GLib.Variant("s", token)
        self.bus.call_sync(PORTAL, DESKTOP, f"org.freedesktop.portal.{interface}", method,
                           GLib.Variant(f"({signature}a{{sv}})", (*arguments, options)), None,
                           Gio.DBusCallFlags.NONE, 10000, None)
        return request

    def open_file(self, title="Open", **options):
        return self.request("FileChooser", "OpenFile", "ss", "", title, **options)

    def save_file(self, title="Save", **options):
        return self.request("FileChooser", "SaveFile", "ss", "", title, **options)

    def screenshot(self, interactive=False):
        return self.request("Screenshot", "Screenshot", "s", "", interactive=GLib.Variant("b", interactive))

    def create_share(self, types=MONITOR | WINDOW, multiple=False):
        """A screen sharing session, ready for start_share()."""
        code, result = self.request("ScreenCast", "CreateSession", "",
                                    session_handle_token=GLib.Variant("s", f"share{next(self.tokens)}")).wait()
        if code != ACCEPTED:
            raise RuntimeError(f"No sharing session: {code}")
        session = result["session_handle"]
        code, _ = self.request("ScreenCast", "SelectSources", "o", session, types=GLib.Variant("u", types),
                               multiple=GLib.Variant("b", multiple)).wait()
        if code != ACCEPTED:
            raise RuntimeError(f"Sources not accepted: {code}")
        return session

    def start_share(self, session):
        return self.request("ScreenCast", "Start", "os", session, "")

    def open_stream(self, session):
        """A connection to PipeWire that only sees the shared streams."""
        reply, descriptors = self.bus.call_with_unix_fd_list_sync(
            PORTAL, DESKTOP, "org.freedesktop.portal.ScreenCast", "OpenPipeWireRemote",
            GLib.Variant("(oa{sv})", (session, {})), None, Gio.DBusCallFlags.NONE, 5000, None, None)
        return descriptors.get(reply.unpack()[0])

    def close_share(self, session):
        self.bus.call_sync(PORTAL, session, "org.freedesktop.portal.Session", "Close", None, None,
                           Gio.DBusCallFlags.NONE, 5000, None)

    def session_closed(self, session):
        while GLib.MainContext.default().iteration(False):
            pass
        return session in self.closed_sessions

    def call(self, interface, method, signature="", *arguments):
        """Something without a question."""
        answer = self.bus.call_sync(PORTAL, DESKTOP, f"org.freedesktop.portal.{interface}", method,
                                    GLib.Variant(f"({signature})", arguments), None, Gio.DBusCallFlags.NONE, 10000, None)
        return answer.unpack() if answer else ()

    def follow(self, interface, signal):
        """The list of what the portal says from now on."""
        heard = []
        self.bus.signal_subscribe(PORTAL, f"org.freedesktop.portal.{interface}", signal, DESKTOP, None,
                                  Gio.DBusSignalFlags.NONE, lambda *arguments: heard.append(arguments[5].unpack()))
        return heard

    @staticmethod
    def listen():
        while GLib.MainContext.default().iteration(False):
            pass

    def close(self):
        """Leaving the bus is also how the portals see an application that crashed."""
        self.bus.close_sync(None)


def folder(path):
    return GLib.Variant("ay", os.fsencode(path) + b"\0")
