"""An invented polkit, which asks when an order says so. The conversation about the password is also invented: see
fake_conversation.cpp. Without that one in the program that asks the person, nothing is asked at all, because the password
would reach PAM of this computer."""

import os
from pathlib import Path

from gi.repository import Gio, GLib

from fake_objects import FakeObjects

NAME = "org.freedesktop.PolicyKit1"
AUTHORITY = "/org/freedesktop/PolicyKit1/Authority"
AGENT = NAME + ".AuthenticationAgent"
SUBJECT = "(sa{sv})"


class FakePermissions(FakeObjects):
    """Orders: "ask KIND MESSAGE [COMMAND]", where the kind is "usual", "code", "locked", "finger", "open" or "broken";
    "withdraw COOKIE"; and "accounts NUMBER..." for those that may allow it. A cookie is the kind with the number of the
    question. It reports "agent" and then ("answer", COOKIE, "allowed", "denied" or "cancelled")."""

    name = NAME
    root = AUTHORITY
    interfaces = {NAME + ".Authority": {"methods": {
        "RegisterAuthenticationAgent": ((SUBJECT, "s", "s"), ()),
        "AuthenticationAgentResponse2": (("u", "s", SUBJECT), ())}}}

    def __init__(self, connection, report):
        super().__init__(connection)
        self.report = report
        self.agent = None
        self.proven = set()
        self.count = 0
        self.accounts = [os.getuid()]
        self.add(AUTHORITY, Authority={})

    def Authority_RegisterAuthenticationAgent(self, _path, subject, locale, path, sender, **_from):
        self.agent = (sender, path)
        self.report("agent", subject[0], locale)

    def Authority_AuthenticationAgentResponse2(self, _path, _number, cookie, _identity, **_from):
        self.proven.add(cookie)

    def agent_is_harmless(self):
        number = self.connection.call_sync("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
                                           "GetConnectionUnixProcessID", GLib.Variant("(s)", (self.agent[0],)), None,
                                           Gio.DBusCallFlags.NONE, 2000, None).unpack()[0]
        return "fake_conversation" in Path(f"/proc/{number}/maps").read_text()

    def call(self, method, arguments, then):
        name, path = self.agent
        self.connection.call(name, path, AGENT, method, arguments, None, Gio.DBusCallFlags.NONE, GLib.MAXINT, None, then)

    def ask(self, kind, message, command=""):
        if not self.agent_is_harmless():
            raise PermissionError("The program that asks would use PAM of this computer")
        self.count += 1
        cookie = f"{kind}-{self.count}"
        details = {"polkit.subject-pid": str(os.getpid()), "polkit.caller-pid": str(os.getpid())}
        if command:
            details["command_line"] = command
        identities = [("unix-user", {"uid": GLib.Variant("u", number)}) for number in self.accounts]

        def answered(connection, result):
            try:
                connection.call_finish(result)
                self.report("answer", cookie, "allowed" if cookie in self.proven else "denied")
            except GLib.Error as error:
                name = Gio.DBusError.get_remote_error(error) or ""
                self.report("answer", cookie, "cancelled" if name.endswith("Error.Cancelled") else name)
        self.call("BeginAuthentication", GLib.Variant("(sssa{ss}sa(sa{sv}))", (
            "org.orla.test", message, "", details, cookie, identities)), answered)

    def obey(self, order, *arguments):
        match order:
            case "ask":
                self.ask(*arguments)
            case "withdraw":
                self.call("CancelAuthentication", GLib.Variant("(s)", arguments), lambda *_: None)
            case "accounts":
                self.accounts = [int(one) for one in arguments]
            case _:
                raise ValueError(order)
