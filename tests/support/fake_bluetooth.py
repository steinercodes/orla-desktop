"""An invented BlueZ for the tests, with the devices of the prototype. It never touches those of the computer."""

import json

from gi.repository import GLib

from fake_objects import LATER, FakeError, FakeObjects

NAME = "org.bluez"
ERROR = "org.bluez.Error"
ADAPTER = "/org/bluez/hci0"
CODE = 71234
# Name, icon, battery and what it asks to pair: O.BTH.list of design/orla-aparelhos.js.
DEVICES = {
    "fone": ("Fone Concha", "audio-headset", 82, None), "caixa": ("Caixa Recife", "audio-card", 55, None),
    "mouse": ("Mouse Seixo", "input-mouse", 91, None), "teclado": ("Teclado Vela", "input-keyboard", 47, "show"),
    "celular": ("Celular Gaivota", "phone", 68, "compare"), "controle": ("Controle Maré", "input-gaming", 14, "allow"),
    "antigo": ("Aparelho antigo", "", None, "pin"), "leitor": ("Leitor", "", None, "passkey"),
}
NAMELESS = "00_00_00_00_00_FF"


class FakeBluetooth(FakeObjects):
    name = NAME
    root = "/"
    interfaces = {
        f"{NAME}.AgentManager1": {"properties": {}, "methods": {
            "RegisterAgent": ("os", ""), "UnregisterAgent": ("o", ""), "RequestDefaultAgent": ("o", "")}},
        f"{NAME}.Adapter1": {
            "properties": {"Address": "s", "Alias": "s", "Powered": "b", "PowerState": "s", "Discoverable": "b",
                           "DiscoverableTimeout": "u", "Discovering": "b"},
            "methods": {"StartDiscovery": ("", ""), "StopDiscovery": ("", ""), "RemoveDevice": ("o", "")}},
        f"{NAME}.Device1": {
            "properties": {"Address": "s", "Name": "s", "Alias": "s", "Icon": "s", "Paired": "b", "Trusted": "b", "Connected": "b",
                           "RSSI": "n", "Adapter": "o"},
            "methods": {"Pair": ("", ""), "CancelPairing": ("", ""), "Connect": ("", ""), "Disconnect": ("", "")}},
        f"{NAME}.Battery1": {"properties": {"Percentage": "y"}, "methods": {}},
    }

    def __init__(self, connection, report):
        super().__init__(connection)
        self.report = report
        self.agent = None
        self.pairing = None
        self.blocked = False
        # Milliseconds between the devices that a search finds, and until one of them answers.
        self.pace = 30
        self.failure = None
        self.add("/org/bluez", AgentManager1={})
        self.add(ADAPTER, Adapter1={"Address": "02:00:00:00:00:02", "Alias": "orla-dev", "Powered": True, "PowerState": "on",
                                    "Discoverable": False, "DiscoverableTimeout": 180, "Discovering": False})

    @staticmethod
    def path(key):
        number = list(DEVICES).index(key) + 1
        return f"{ADAPTER}/dev_00_00_00_00_00_{number:02X}"

    def key(self, path):
        return next(key for key in DEVICES if self.path(key) == path)

    def put(self, key, paired):
        name, icon, battery, _ = DEVICES[key]
        properties = {"Address": self.path(key)[-17:].replace("_", ":"), "Name": name, "Alias": name, "Paired": paired, "Trusted": paired,
                      "Connected": False, "Adapter": ADAPTER}
        if icon:
            properties["Icon"] = icon
        if not paired:
            properties["RSSI"] = -50
        self.add(self.path(key), Device1=properties)

    def written(self, path, short, name, value):
        if name == "Powered":
            if value and self.blocked:
                return
            if not value:
                self.change(path, short, Discovering=False, Discoverable=False)
                for one in [one for one in self.objects if one.startswith(f"{ADAPTER}/")]:
                    if self.get(one, "Device1", "Connected"):
                        self.disconnect(one)
            self.change(path, short, PowerState="on" if value else "off-blocked" if self.blocked else "off")
        if name == "Alias" and not value:
            value = self.get(path, short, "Name")
        self.report("set", name, value)
        super().written(path, short, name, value)

    def AgentManager1_RegisterAgent(self, _path, agent, capability, sender, **_):
        self.agent = (sender, agent)
        self.report("agent", capability)

    def AgentManager1_UnregisterAgent(self, *_, **__):
        self.agent = None

    def AgentManager1_RequestDefaultAgent(self, *_, **__):
        self.report("default agent")

    def Adapter1_StartDiscovery(self, path, **_):
        self.report("search")
        self.change(path, "Adapter1", Discovering=True)
        waiting = [key for key in DEVICES if self.path(key) not in self.objects]

        def find():
            if not self.get(path, "Adapter1", "Discovering"):
                return False
            if not waiting:
                if f"{ADAPTER}/dev_{NAMELESS}" not in self.objects:
                    self.add(f"{ADAPTER}/dev_{NAMELESS}", Device1={
                        "Address": NAMELESS.replace("_", ":"), "Alias": NAMELESS.replace("_", "-"), "Paired": False, "Trusted": False,
                        "Connected": False, "RSSI": -90, "Adapter": ADAPTER})
                return False
            self.put(waiting.pop(0), paired=False)
            return True
        GLib.timeout_add(self.pace, find)

    def Adapter1_StopDiscovery(self, path, **_):
        if not self.get(path, "Adapter1", "Discovering"):
            raise FakeError(f"{ERROR}.Failed", "No discovery started")
        self.report("stop")
        self.change(path, "Adapter1", Discovering=False)

    def Adapter1_RemoveDevice(self, _path, device, **_):
        self.report("remove", self.key(device))
        self.remove(device)

    def disconnect(self, path):
        self.change(path, "Device1", Connected=False)
        interface = f"{NAME}.Battery1"
        if interface in self.objects[path]:
            del self.objects[path][interface]
            self.connection.unregister_object(self.registrations[path].pop())
            self.emit("/", "org.freedesktop.DBus.ObjectManager", "InterfacesRemoved",
                                        GLib.Variant("(oas)", (path, [interface])))

    def connect(self, path):
        self.change(path, "Device1", Connected=True)
        battery = DEVICES[self.key(path)][2]
        interface = f"{NAME}.Battery1"
        if battery is not None:
            self.objects[path][interface] = {"Percentage": GLib.Variant("y", battery)}
            self.registrations[path].append(
                self.connection.register_object(path, self.description(interface), self.answer, self.read, self.write))
            self.emit("/", "org.freedesktop.DBus.ObjectManager", "InterfacesAdded",
                                        GLib.Variant("(oa{sa{sv}})", (path, {interface: self.objects[path][interface]})))

    def later(self, function):
        GLib.timeout_add(self.pace, lambda: function() and False)

    def Device1_Connect(self, path, invocation, **_):
        self.report("connect", self.key(path))
        failure, self.failure = self.failure, None

        def end():
            if failure:
                invocation.return_dbus_error(f"{ERROR}.{failure[0]}", failure[1])
                return
            self.connect(path)
            invocation.return_value(None)
        self.later(end)
        return LATER

    def Device1_Disconnect(self, path, **_):
        self.report("disconnect", self.key(path))
        self.disconnect(path)

    def Device1_CancelPairing(self, path, **_):
        self.report("cancel", self.key(path))
        self.end_pairing("AuthenticationCanceled")

    def end_pairing(self, error=None):
        if self.pairing:
            (path, invocation), self.pairing = self.pairing, None
            if error:
                invocation.return_dbus_error(f"{ERROR}.{error}", error)
            else:
                self.change(path, "Device1", Paired=True)
                invocation.return_value(None)

    def Device1_Pair(self, path, invocation, **_):
        key = self.key(path)
        self.report("pair", key)
        self.pairing = (path, invocation)
        method, arguments, output = {
            None: (None, None, None), "show": ("DisplayPasskey", ("(ouq)", (path, CODE, 0)), "()"),
            "compare": ("RequestConfirmation", ("(ou)", (path, CODE)), "()"), "allow": ("RequestAuthorization", ("(o)", (path,)), "()"),
            "pin": ("RequestPinCode", ("(o)", (path,)), "(s)"), "passkey": ("RequestPasskey", ("(o)", (path,)), "(u)")}[DEVICES[key][3]]
        if method is None:
            self.later(self.end_pairing)
            return LATER
        if self.agent is None:
            raise FakeError(f"{ERROR}.AuthenticationFailed")

        def answered(bus, result):
            try:
                answer = bus.call_finish(result).unpack()
            except GLib.Error:
                self.end_pairing("AuthenticationRejected")
                return
            self.report("answer", *answer)
            if method != "DisplayPasskey":
                self.end_pairing()
        self.connection.call(self.agent[0], self.agent[1], f"{NAME}.Agent1", method, GLib.Variant(*arguments),
                             GLib.VariantType(output), 0, 60000, None, answered)
        return LATER

    def obey(self, command, *arguments):
        """"put KEY" a paired one, "near KEY", "connect KEY", "disconnect KEY", "battery KEY PERCENT", "typed", "cancel",
        "fail NAME MESSAGE" for the next connection, "block", "unblock", "pace MILLISECONDS" and "devices JSON"."""
        match command:
            case "put" | "near":
                self.put(arguments[0], paired=command == "put")
            case "connect" | "disconnect":
                getattr(self, command)(self.path(arguments[0]))
            case "battery":
                self.change(self.path(arguments[0]), "Battery1", Percentage=int(arguments[1]))
            case "typed":
                self.end_pairing()
            case "cancel":
                sender, agent = self.agent
                self.connection.call(sender, agent, f"{NAME}.Agent1", "Cancel", None, None, 0, 1000, None, None)
                self.end_pairing("AuthenticationTimeout")
            case "fail":
                self.failure = arguments
            case "block":
                self.blocked = True
                self.written(ADAPTER, "Adapter1", "Powered", False)
            case "unblock":
                self.blocked = False
                self.change(ADAPTER, "Adapter1", PowerState="off")
            case "pace":
                self.pace = int(arguments[0])
            case "devices":
                for key in json.loads(arguments[0]):
                    self.put(key, paired=True)
            case _:
                raise AssertionError(f"Unknown order: {command}")
