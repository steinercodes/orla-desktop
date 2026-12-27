"""An invented UPower, power-profiles-daemon and logind, with only what Orla uses of them. Nothing here acts on the
computer: an order to turn off is only written down."""

import os

from gi.repository import Gio, GLib

from fake_objects import LATER, FakeError, FakeObjects

BATTERY = "/org/freedesktop/UPower/devices/DisplayDevice"
PROFILES = "/org/freedesktop/UPower/PowerProfiles"
LOGIN = "/org/freedesktop/login1"

# Of UpDeviceState.
STATES = {"charging": 1, "discharging": 2, "empty": 3, "full": 4, "waiting": 5}


class FakeBattery(FakeObjects):
    name = "org.freedesktop.UPower"
    root = "/org/freedesktop/UPower"
    interfaces = {"org.freedesktop.UPower.Device": {"properties": {
        "Type": "u", "IsPresent": "b", "State": "u", "Percentage": "d", "TimeToEmpty": "x", "TimeToFull": "x"}}}

    def __init__(self, connection, present):
        super().__init__(connection)
        # The one of a computer without a battery is also there, and says that it is not present.
        self.add(BATTERY, Device={"Type": 2 if present else 0, "IsPresent": present, "State": 2 if present else 0,
                                  "Percentage": 86.0 if present else 0.0, "TimeToEmpty": 0, "TimeToFull": 0})

    def battery(self, state, percent, minutes=0):
        seconds = int(minutes) * 60
        self.change(BATTERY, "Device", IsPresent=True, Type=2, State=STATES[state], Percentage=float(percent),
                    TimeToFull=seconds if state == "charging" else 0,
                    TimeToEmpty=seconds if state == "discharging" else 0)


class FakeProfiles(FakeObjects):
    name = "org.freedesktop.UPower.PowerProfiles"
    root = PROFILES
    interfaces = {name: {"properties": {"ActiveProfile": "s", "Profiles": "aa{sv}", "PerformanceDegraded": "s"}}}

    def __init__(self, connection, report, names=("power-saver", "balanced", "performance")):
        super().__init__(connection)
        self.report = report
        self.refuses = False
        self.names = names
        self.add(PROFILES, PowerProfiles={"ActiveProfile": "balanced", "PerformanceDegraded": "", "Profiles": [
            {"Profile": GLib.Variant("s", name), "Driver": GLib.Variant("s", "multiple")} for name in names]})

    def write(self, _connection, _sender, path, _interface, name, value):
        profile = value.unpack()
        self.report("profile", profile)
        if self.refuses or name != "ActiveProfile" or profile not in self.names:
            return False
        self.change(path, "PowerProfiles", ActiveProfile=profile)
        return True


class FakeLogin(FakeObjects):
    name = "org.freedesktop.login1"
    root = LOGIN
    interfaces = {"org.freedesktop.login1.Session": {
        "properties": {"Class": "s", "State": "s"}, "methods": {"Activate": ((), ())}}, "org.freedesktop.login1.Manager": {"methods": {
        "ListSessions": ((), ("a(susso)",)),
        "CanSuspend": ((), ("s",)), "CanReboot": ((), ("s",)), "CanPowerOff": ((), ("s",)),
        "Suspend": (("b",), ()), "Reboot": (("b",), ()), "PowerOff": (("b",), ()),
        "Inhibit": (("s", "s", "s", "s"), ("h",)), "ListInhibitors": ((), ("a(ssssuu)",))}}}

    def __init__(self, connection, report):
        super().__init__(connection)
        self.report = report
        self.answers = {"suspend": "yes", "restart": "yes", "turn-off": "yes"}
        self.refuses = False
        # As the ones of any computer: they only ask for a moment.
        self.inhibitors = [("sleep", "NetworkManager", "NetworkManager needs to turn off networks", "delay")]
        self.add(LOGIN, Manager={})
        # The one of who runs the test, and one that came by the network.
        self.sessions = {}
        self.add_session("2", "seat0", "user", "active")
        self.add_session("5", "", "user", "active")

    def add_session(self, number, seat, kind, state):
        self.sessions[number] = (number, os.getuid(), "visitante", seat, f"{LOGIN}/session/_3{number}")
        self.add(self.sessions[number][-1], Session={"Class": kind, "State": state})

    def Manager_ListSessions(self, *_, **_from):
        return (list(self.sessions.values()),)

    def Session_Activate(self, path, **_from):
        self.report("activate", next(number for number, *_, place in self.sessions.values() if place == path))

    def Manager_CanSuspend(self, *_, **_from):
        return (self.answers["suspend"],)

    def Manager_CanReboot(self, *_, **_from):
        return (self.answers["restart"],)

    def Manager_CanPowerOff(self, *_, **_from):
        return (self.answers["turn-off"],)

    def Manager_ListInhibitors(self, *_, **_from):
        return ([(*one, os.getuid(), os.getpid()) for one in self.inhibitors],)

    def Manager_Inhibit(self, _path, what, _who, _why, mode, invocation, **_from):
        """Holds it for as long as whoever asked keeps the other end of a pipe open, as logind does."""
        if self.refuses:
            raise FakeError("org.freedesktop.DBus.Error.AccessDenied")

        def let_go(*_):
            os.close(end)
            self.report("released", what)
            return GLib.SOURCE_REMOVE

        end, held = os.pipe()
        GLib.unix_fd_add_full(GLib.PRIORITY_DEFAULT, end, GLib.IOCondition.HUP, let_go)
        files = Gio.UnixFDList.new()
        files.append(held)
        os.close(held)
        self.report("inhibit", what, mode)
        invocation.return_value_with_unix_fd_list(GLib.Variant("(h)", (0,)), files)
        return LATER

    def sleep(self, begins):
        self.emit(LOGIN, "org.freedesktop.login1.Manager", "PrepareForSleep", GLib.Variant("(b)", (begins,)))

    def act(self, what):
        self.report(what)
        if self.refuses:
            raise FakeError("org.freedesktop.DBus.Error.AccessDenied")

    def Manager_Suspend(self, *_, **_from):
        self.act("suspend")

    def Manager_Reboot(self, *_, **_from):
        self.act("restart")

    def Manager_PowerOff(self, *_, **_from):
        self.act("turn-off")


class FakePower:
    """Orders: "battery STATE PERCENT [MINUTES]", "profile NAME", "can ACTION ANSWER", "block WHAT WHO WHY", "unblock",
    "sleep", "wake", "refuse", and "greeter" and "no-greeter" for a login screen that is there already."""

    def __init__(self, connection, report, battery=True):
        self.battery = FakeBattery(connection, battery)
        self.profiles = FakeProfiles(connection, report)
        self.login = FakeLogin(connection, report)

    def obey(self, order, *arguments):
        match order:
            case "battery":
                self.battery.battery(*arguments)
            case "profile":
                self.profiles.change(PROFILES, "PowerProfiles", ActiveProfile=arguments[0])
            case "can":
                self.login.answers[arguments[0]] = arguments[1]
            case "block":
                self.login.inhibitors.append((*arguments, "block"))
            case "unblock":
                del self.login.inhibitors[1:]
            case "sleep" | "wake":
                self.login.sleep(order == "sleep")
            case "greeter":
                self.login.add_session("c9", "seat0", "greeter", "online")
            case "no-greeter":
                self.login.remove(self.login.sessions.pop("c9")[-1])
            case "refuse":
                self.profiles.refuses = self.login.refuses = True
            case _:
                raise ValueError(order)
