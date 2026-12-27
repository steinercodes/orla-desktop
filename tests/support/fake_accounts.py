"""An invented AccountsService, hostnamed and GDM, with only what Orla uses of them. No account of the computer is read or
changed: these ones only exist here."""

import os

from gi.repository import GLib

from fake_objects import FakeError, FakeObjects

ACCOUNTS = "/org/freedesktop/Accounts"
HOST = "/org/freedesktop/hostname1"
FACTORY = "/org/gnome/DisplayManager/LocalDisplayFactory"
DENIED = "org.freedesktop.Accounts.Error.PermissionDenied"


class FakeAccounts(FakeObjects):
    name = "org.freedesktop.Accounts"
    root = ACCOUNTS
    interfaces = {
        "org.freedesktop.Accounts": {"methods": {
            "ListCachedUsers": ((), ("ao",)), "FindUserById": (("x",), ("o",)),
            "CreateUser": (("s", "s", "i"), ("o",)), "DeleteUser": (("x", "b"), ())}},
        "org.freedesktop.Accounts.User": {
            "properties": {"Uid": "t", "UserName": "s", "RealName": "s", "AccountType": "i", "IconFile": "s", "Locked": "b",
                           "PasswordMode": "i", "SystemAccount": "b"},
            "methods": {"SetRealName": (("s",), ()), "SetIconFile": (("s",), ()), "SetPassword": (("s", "s"), ())}},
    }

    def __init__(self, connection, report):
        super().__init__(connection)
        self.report = report
        self.refuses = self.fails = ""
        self.add(ACCOUNTS, Accounts={})
        self.own = self.add_user(os.getuid(), "visitante", "Visitante", administrator=True)
        self.add_user(1501, "marina", "Marina Prado")

    def add_user(self, number, login, name, administrator=False, mode=0, locked=False, icon="", system=False):
        return self.add(f"{ACCOUNTS}/User{number}", User={
            "Uid": number, "UserName": login, "RealName": name, "AccountType": int(administrator), "IconFile": icon,
            "Locked": locked, "PasswordMode": mode, "SystemAccount": system})

    def users(self):
        return [path for path in self.objects if path != ACCOUNTS]

    def alter(self, path, **values):
        self.change(path, "User", **values)
        self.emit(path, "org.freedesktop.Accounts.User", "Changed", None)

    def guard(self, method):
        if self.refuses == method:
            raise FakeError(DENIED)
        if self.fails == method:
            raise FakeError("org.freedesktop.Accounts.Error.Failed")

    def Accounts_ListCachedUsers(self, *_, **_from):
        return ([path for path in self.users() if path != self.own],)

    def Accounts_FindUserById(self, _path, number, **_from):
        for path in self.users():
            if self.get(path, "User", "Uid") == number:
                return (path,)
        raise FakeError("org.freedesktop.Accounts.Error.Failed")

    def Accounts_CreateUser(self, _path, login, name, kind, **_from):
        self.report("create", login, name, kind)
        self.guard("create")
        number = 1600 + len(self.objects)
        # As the one of the system: closed until it has a password.
        path = self.add_user(number, login, name, administrator=kind == 1, locked=True)
        self.emit(ACCOUNTS, "org.freedesktop.Accounts", "UserAdded", GLib.Variant("(o)", (path,)))
        return (path,)

    def Accounts_DeleteUser(self, _path, number, files, **_from):
        self.report("delete", number, files)
        self.guard("delete")
        path = f"{ACCOUNTS}/User{number}"
        self.remove(path)
        self.emit(ACCOUNTS, "org.freedesktop.Accounts", "UserDeleted", GLib.Variant("(o)", (path,)))

    def User_SetRealName(self, path, name, **_from):
        self.report("name", self.get(path, "User", "UserName"), name)
        self.guard("name")
        self.alter(path, RealName=name)

    def User_SetIconFile(self, path, file, **_from):
        with open(file, "rb") as picture:
            head = picture.read(8)
        self.report("icon", self.get(path, "User", "UserName"), head == b"\x89PNG\r\n\x1a\n")
        self.guard("icon")
        self.alter(path)

    def User_SetPassword(self, path, password, hint, **_from):
        self.report("password", self.get(path, "User", "UserName"), password, hint)
        self.guard("password")
        self.alter(path, Locked=False, PasswordMode=0)

    def obey(self, order, *arguments):
        match order:
            case "refuse":
                self.refuses, = arguments
            case "fail":
                self.fails, = arguments
            case "accept":
                self.refuses = self.fails = ""
            case "add":
                number, login, name, *more = arguments
                path = self.add_user(int(number), login, name, icon=more[0] if more else "", system="system" in more[1:],
                                     mode=2 if "open" in more[1:] else 0, locked="locked" in more[1:])
                self.emit(ACCOUNTS, "org.freedesktop.Accounts", "UserAdded", GLib.Variant("(o)", (path,)))
            case "remove":
                path = f"{ACCOUNTS}/User{arguments[0]}"
                self.remove(path)
                self.emit(ACCOUNTS, "org.freedesktop.Accounts", "UserDeleted", GLib.Variant("(o)", (path,)))
            case _:
                raise ValueError(order)


class FakePeople(FakeAccounts):
    """As the login screen sees them: it runs in an account of the system, which nobody enters."""

    def __init__(self, connection, report):
        super().__init__(connection, report)
        self.change(self.own, "User", UserName="greeter", RealName="Greeter", AccountType=0, SystemAccount=True)
        self.add_user(1500, "visitante", "Visitante", administrator=True)


class FakeHost(FakeObjects):
    name = "org.freedesktop.hostname1"
    root = HOST
    interfaces = {name: {"properties": {"Hostname": "s", "PrettyHostname": "s"},
                         "methods": {"SetPrettyHostname": (("s", "b"), ())}}}

    def __init__(self, connection, report):
        super().__init__(connection)
        self.report = report
        self.refuses = False
        self.add(HOST, hostname1={"Hostname": "orla", "PrettyHostname": "Orla de mesa"})

    def hostname1_SetPrettyHostname(self, path, name, interactive, **_from):
        self.report("computer", name, interactive)
        if self.refuses:
            raise FakeError("org.freedesktop.DBus.Error.AccessDenied")
        self.change(path, "hostname1", PrettyHostname=name)

    def obey(self, order):
        self.refuses = {"refuse": True, "accept": False}[order]


class FakeGdm(FakeObjects):
    """Its sessions are the ones of the invented logind, in fake_power.py."""

    name = "org.gnome.DisplayManager"
    root = "/org/gnome/DisplayManager"
    interfaces = {"org.gnome.DisplayManager.LocalDisplayFactory": {"methods": {"CreateTransientDisplay": ((), ("o",))}}}

    def __init__(self, connection, report):
        super().__init__(connection)
        self.report = report
        self.refuses = False
        self.add(FACTORY, LocalDisplayFactory={})

    def LocalDisplayFactory_CreateTransientDisplay(self, *_, **_from):
        self.report("display")
        if self.refuses:
            raise FakeError("org.gnome.DisplayManager.LocalDisplayFactory.Error.General")
        return ("/org/gnome/DisplayManager/Displays/1",)

    def obey(self, order):
        self.refuses = {"refuse": True, "accept": False}[order]
