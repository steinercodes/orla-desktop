"""An invented NetworkManager for the tests, with the networks of the prototype. It never touches those of the computer."""

import json

from gi.repository import GLib

from fake_objects import FakeError, FakeObjects

BASE = "/org/freedesktop/NetworkManager"
NAME = "org.freedesktop.NetworkManager"
NOTHING = "/"
# States of a connection and of a device, and the reasons of a failure, as in nm-dbus-interface.h.
ACTIVATING, ACTIVATED, DEACTIVATING, DEACTIVATED = 1, 2, 3, 4
UNAVAILABLE, DISCONNECTED, PREPARE, CONFIG, NEED_AUTH, IP_CONFIG, IP_CHECK, READY = 20, 30, 40, 50, 60, 70, 80, 100
FAILED = 120
NO_SECRETS, SSID_NOT_FOUND = 7, 53
# Name, strength, security, frequency, rate: O.NET.list of design/orla-aparelhos.js.
NETWORKS = (("Orla-Casa", 90, "WPA3", 5220, 866), ("Orla-Casa 2.4", 65, "WPA2", 2437, 144), ("Café do Porto", 62, None, 2462, 72),
            ("Farol 5G", 88, "WPA2", 5745, 780), ("Convidados", 45, "WPA2", 2412, 54), ("Vizinho do 302", 20, "WPA2", 2452, 36))
PASSWORD = "senha-inventada"
SECURITY = {None: (0, 0, 0), "WEP": (1, 0, 0), "WPA2": (1, 0, 0x100 | 0x80 | 0x08), "WPA3": (1, 0, 0x400 | 0x80 | 0x08),
            "802.1X": (1, 0, 0x200 | 0x80 | 0x08)}


def plain(value):
    """Of GLib, as JSON has it."""
    if isinstance(value, dict):
        return {key: plain(one) for key, one in value.items()}
    if isinstance(value, (list, tuple)):
        if value and all(isinstance(one, int) and not isinstance(one, bool) for one in value):
            return bytes(value).decode(errors="replace") if all(0 <= one < 256 for one in value) else list(value)
        return [plain(one) for one in value]
    return value


class FakeNetwork(FakeObjects):
    name = NAME
    root = "/org/freedesktop"
    interfaces = {
        NAME: {
            "properties": {"WirelessEnabled": "b", "WirelessHardwareEnabled": "b", "NetworkingEnabled": "b", "State": "u",
                           "Connectivity": "u", "ConnectivityCheckUri": "s", "PrimaryConnection": "o", "ActiveConnections": "ao", "Devices": "ao"},
            "methods": {"ActivateConnection": ("ooo", "o"), "DeactivateConnection": ("o", ""),
                        "AddAndActivateConnection2": (("a{sa{sv}}", "o", "o", "a{sv}"), ("o", "o", "a{sv}"))}},
        f"{NAME}.Settings": {"properties": {"Hostname": "s"}, "methods": {"GetConnectionByUuid": ("s", "o")}},
        f"{NAME}.AgentManager": {"properties": {}, "methods": {"RegisterWithCapabilities": ("su", ""), "Unregister": ("", "")}},
        f"{NAME}.Settings.Connection": {
            "properties": {"Unsaved": "b", "Flags": "u", "Filename": "s"},
            "methods": {"GetSettings": ((), ("a{sa{sv}}",)), "Update2": (("a{sa{sv}}", "u", "a{sv}"), ("a{sv}",)), "Delete": ("", ""),
                        "GetSecrets": (("s",), ("a{sa{sv}}",))}},
        f"{NAME}.Device": {
            "properties": {"DeviceType": "u", "Interface": "s", "State": "u", "StateReason": "(uu)", "ActiveConnection": "o",
                           "Ip4Config": "o", "HwAddress": "s", "Managed": "b"},
            "methods": {"Disconnect": ("", ""), "Reapply": (("a{sa{sv}}", "t", "u"), ())}},
        f"{NAME}.Device.Wireless": {
            "properties": {"AccessPoints": "ao", "ActiveAccessPoint": "o", "Bitrate": "u", "LastScan": "x", "PermHwAddress": "s",
                           "WirelessCapabilities": "u"},
            "methods": {"RequestScan": (("a{sv}",), ())}},
        f"{NAME}.Device.Wired": {"properties": {"Speed": "u", "Carrier": "b"}, "methods": {}},
        f"{NAME}.AccessPoint": {
            "properties": {"Flags": "u", "WpaFlags": "u", "RsnFlags": "u", "Ssid": "ay", "Frequency": "u", "HwAddress": "s",
                           "Mode": "u", "MaxBitrate": "u", "Strength": "y"}, "methods": {}},
        f"{NAME}.Connection.Active": {
            "properties": {"Connection": "o", "SpecificObject": "o", "Id": "s", "Uuid": "s", "Type": "s", "State": "u", "Devices": "ao",
                           "Default": "b", "Ip4Config": "o"}, "methods": {}},
        f"{NAME}.IP4Config": {"properties": {"AddressData": "aa{sv}", "Gateway": "s"}, "methods": {}},
    }

    def __init__(self, connection, report):
        super().__init__(connection)
        self.report = report
        self.agents = {}
        self.settings = {}
        # {active connection: (agent, connection)} of the questions without an answer.
        self.asked = {}
        # Milliseconds of each step of a connection.
        self.pace = 30
        self.refuses = False
        # Whether the networks want the person to enter on a page before they let anything through.
        self.wants_entry = False
        # The reason why the next connection fails.
        self.failure = 0
        # {name: security} of the networks that do not say their name.
        self.hidden = {}
        self.add(BASE, **{"NetworkManager": {
            "WirelessEnabled": True, "WirelessHardwareEnabled": True, "NetworkingEnabled": True, "State": 20, "Connectivity": 1,
            "ConnectivityCheckUri": "http://check.example/",
            "PrimaryConnection": NOTHING, "ActiveConnections": [], "Devices": []}})
        self.add(f"{BASE}/Settings", Settings={"Hostname": "orla-dev"})
        self.add(f"{BASE}/AgentManager", AgentManager={})
        self.wifi = None
        self.cable = None

    def full_name(self, short):
        return NAME if short == "NetworkManager" else super().full_name(short)

    def change(self, path, short, **values):
        before = self.get(path, "Device", "State") if short == "Device" else None
        super().change(path, short, **values)
        if short == "Device" and values.get("State", before) != before:
            _, reason = values.get("StateReason", (0, 0))
            self.emit(path, f"{NAME}.Device", "StateChanged",
                                        GLib.Variant("(uuu)", (values["State"], before, reason)))

    # The devices.
    def add_wifi(self):
        self.wifi = self.add(f"{BASE}/Devices/1", Device={
            "DeviceType": 2, "Interface": "wlan0", "State": DISCONNECTED, "StateReason": (DISCONNECTED, 0), "ActiveConnection": NOTHING,
            "Ip4Config": NOTHING, "HwAddress": "D2:11:22:33:44:55", "Managed": True}, Device_Wireless={
            "AccessPoints": [], "ActiveAccessPoint": NOTHING, "Bitrate": 0, "LastScan": -1, "PermHwAddress": "A4:5E:60:C1:22:9D",
            "WirelessCapabilities": 0x40 | 0x2 | 0x200 | 0x400})
        for network in NETWORKS:
            self.add_network(*network)
        self.list_devices()

    def add_network(self, name, strength, security, frequency, rate):
        flags, wpa, rsn = SECURITY[security]
        path = self.add(self.new_path(f"{BASE}/AccessPoint"), AccessPoint={
            "Flags": flags, "WpaFlags": wpa, "RsnFlags": rsn, "Ssid": name.encode(), "Frequency": frequency,
            "HwAddress": "00:11:22:33:44:%02X" % self.numbers[f"{BASE}/AccessPoint"], "Mode": 2, "MaxBitrate": rate * 1000,
            "Strength": strength})
        self.change(self.wifi, "Device_Wireless", AccessPoints=[*self.get(self.wifi, "Device_Wireless", "AccessPoints"), path])
        return path

    def gone(self, path):
        self.change(self.wifi, "Device_Wireless",
                    AccessPoints=[one for one in self.get(self.wifi, "Device_Wireless", "AccessPoints") if one != path])
        self.remove(path)

    def network(self, name):
        return next((path for path, one in self.objects.items() if f"{NAME}.AccessPoint" in one
                     and bytes(self.get(path, "AccessPoint", "Ssid")).decode() == name), None)

    def add_cable(self):
        self.cable = self.add(f"{BASE}/Devices/2", Device={
            "DeviceType": 1, "Interface": "eth0", "State": UNAVAILABLE, "StateReason": (UNAVAILABLE, 0), "ActiveConnection": NOTHING,
            "Ip4Config": NOTHING, "HwAddress": "02:00:00:00:00:01", "Managed": True}, Device_Wired={"Speed": 1000, "Carrier": False})
        self.list_devices()

    def list_devices(self):
        self.change(BASE, "NetworkManager", Devices=[one for one in (self.wifi, self.cable) if one])

    # What is saved.
    def save(self, name, security, **options):
        settings = {"connection": {"id": GLib.Variant("s", name), "uuid": GLib.Variant("s", f"uuid-{len(self.settings) + 1}"),
                                   "type": GLib.Variant("s", "802-11-wireless")},
                    "802-11-wireless": {"ssid": GLib.Variant("ay", name.encode())}}
        if security:
            settings["802-11-wireless-security"] = {"key-mgmt": GLib.Variant("s", "sae" if security == "WPA3" else "wpa-psk"),
                                                    "psk": GLib.Variant("s", options.pop("password", PASSWORD))}
        return self.keep(settings)

    def keep(self, settings):
        path = self.add(self.new_path(f"{BASE}/Settings"), Settings_Connection={"Unsaved": False, "Flags": 0, "Filename": ""})
        self.settings[path] = settings
        return path

    def Settings_Connection_GetSettings(self, path, **_):
        # Never the secrets, as the real one.
        return ({group: {key: value for key, value in values.items() if key not in ("psk", "wep-key0")}
                 for group, values in self.settings[path].items()},)

    def Settings_Connection_Update2(self, path, settings, flags, _options, invocation, **_):
        self.allowed()
        news = invocation.get_parameters().get_child_value(0)
        old = self.settings[path].get("802-11-wireless-security", {}).get("psk")
        self.settings[path] = {group.get_child_value(0).unpack(): {
            entry.get_child_value(0).unpack(): entry.get_child_value(1).get_variant()
            for entry in (group.get_child_value(1).get_child_value(i) for i in range(group.get_child_value(1).n_children()))}
            for group in (news.get_child_value(i) for i in range(news.n_children()))}
        for group in ("ipv4", "ipv6"):
            values = self.settings[path].get(group, {})
            if "dns-data" in values and values.get("method", GLib.Variant("s", "auto")).unpack() in ("disabled", "ignore"):
                raise FakeError(f"{NAME}.Settings.Connection.InvalidProperty", f"{group}.dns-data: not allowed")
        security = self.settings[path].get("802-11-wireless-security")
        if security is not None and "psk" not in security and old:
            security["psk"] = old
        self.report("update", self.identifier(path), plain(settings), flags)
        self.emit(path, f"{NAME}.Settings.Connection", "Updated", None)
        return ({},)

    def Settings_Connection_Delete(self, path, **_):
        self.allowed()
        self.report("delete", self.identifier(path))
        for active in self.get(BASE, "NetworkManager", "ActiveConnections"):
            if self.get(active, "Connection_Active", "Connection") == path:
                self.end(active)
        self.remove(path)
        del self.settings[path]

    def Settings_GetConnectionByUuid(self, _path, uuid, **_):
        for path, settings in self.settings.items():
            if "uuid" in settings["connection"] and settings["connection"]["uuid"].unpack() == uuid:
                return (path,)
        raise FakeError(f"{NAME}.Settings.InvalidConnection", "No connection with this UUID")

    def Settings_Connection_GetSecrets(self, path, group, **_):
        self.allowed()
        self.report("secrets asked", self.identifier(path))
        return ({group: {"psk": self.settings[path][group]["psk"]}},)

    def makes_network(self, connection):
        mode = self.settings[connection].get("802-11-wireless", {}).get("mode")
        return mode is not None and mode.unpack() == "ap"

    def identifier(self, path):
        return self.settings[path]["connection"]["id"].unpack()

    def allowed(self):
        if self.refuses:
            raise FakeError(f"{NAME}.PermissionDenied", "Not authorized")

    # Going to a network.
    def ActivateConnection(self, *arguments, **more):
        return self.NetworkManager_ActivateConnection(*arguments, **more)

    def NetworkManager_ActivateConnection(self, _path, connection, device, access_point, **_):
        self.allowed()
        name = self.identifier(connection)
        self.report("activate", name)
        return (self.begin(connection, device if device != NOTHING else self.wifi, access_point, temporary=False),)

    def NetworkManager_AddAndActivateConnection2(self, _path, settings, device, access_point, options, invocation, **_):
        self.allowed()
        given = invocation.get_parameters().get_child_value(0)
        kept = {group.get_child_value(0).unpack(): {
            entry.get_child_value(0).unpack(): entry.get_child_value(1).get_variant()
            for entry in (group.get_child_value(1).get_child_value(i) for i in range(group.get_child_value(1).n_children()))}
            for group in (given.get_child_value(i) for i in range(given.n_children()))}
        name = bytes(settings["802-11-wireless"]["ssid"]).decode()
        kept.setdefault("connection", {}).setdefault("id", GLib.Variant("s", name))
        self.report("add", name, plain(settings), plain(options))
        connection = self.keep(kept)
        return (connection, self.begin(connection, device, access_point, temporary=True), {})

    def NetworkManager_DeactivateConnection(self, _path, active, **_):
        self.allowed()
        self.report("deactivate", self.get(active, "Connection_Active", "Id"))
        self.end(active)

    def begin(self, connection, device, access_point, temporary):
        for other in self.get(BASE, "NetworkManager", "ActiveConnections"):
            if device in self.get(other, "Connection_Active", "Devices"):
                self.end(other)
        active = self.add(self.new_path(f"{BASE}/ActiveConnection"), Connection_Active={
            "Connection": connection, "SpecificObject": access_point, "Id": self.identifier(connection),
            "Uuid": self.settings[connection]["connection"].get("uuid", GLib.Variant("s", "")).unpack(),
            "Type": self.settings[connection]["connection"].get("type", GLib.Variant("s", "802-11-wireless")).unpack(),
            "State": ACTIVATING, "Devices": [device], "Default": False, "Ip4Config": NOTHING})
        self.list_active([*self.get(BASE, "NetworkManager", "ActiveConnections"), active])
        self.change(device, "Device", ActiveConnection=active)
        steps = iter((PREPARE, CONFIG, NEED_AUTH, CONFIG, IP_CONFIG, IP_CHECK))

        def step():
            if active not in self.objects:
                return False
            state = next(steps, READY)
            if state == IP_CONFIG and self.failure:
                self.fail(active, device, self.failure)
                return False
            if state == NEED_AUTH:
                return self.authenticate(active, connection, device, step)
            if state == READY:
                self.arrive(active, connection, device, access_point)
                return False
            self.change(device, "Device", State=state, StateReason=(state, 0))
            GLib.timeout_add(self.pace, step)
            return False
        GLib.timeout_add(self.pace, step)
        return active

    def authenticate(self, active, connection, device, step):
        """The right password, or one that an agent gives."""
        security = self.settings[connection].get("802-11-wireless-security")
        if security is None or self.makes_network(connection) or ("psk" in security and security["psk"].unpack() == PASSWORD):
            GLib.timeout_add(self.pace, step)
            return False
        self.change(device, "Device", State=NEED_AUTH, StateReason=(NEED_AUTH, 0))
        if not self.agents:
            self.fail(active, device, NO_SECRETS)
            return False
        sender, _ = list(self.agents.items())[-1]
        settings = {group: {key: value for key, value in values.items() if key != "psk"}
                    for group, values in self.settings[connection].items()}
        flags = 0x1 | 0x4 | (0x2 if "psk" in security else 0)

        self.asked[active] = (sender, connection)

        def answered(bus, result):
            self.asked.pop(active, None)
            try:
                secrets = bus.call_finish(result).unpack()[0]
                security["psk"] = GLib.Variant("s", secrets["802-11-wireless-security"]["psk"])
            except (GLib.Error, KeyError):
                self.fail(active, device, NO_SECRETS)
                return
            self.report("secret", self.identifier(connection), security["psk"].unpack() == PASSWORD)
            if active in self.objects:
                self.authenticate(active, connection, device, step)
        self.connection.call(sender, f"{BASE}/SecretAgent", f"{NAME}.SecretAgent", "GetSecrets", GLib.Variant(
            "(a{sa{sv}}osasu)", (settings, connection, "802-11-wireless-security", [], flags)), None, 0, 120000, None, answered)
        return False

    def fail(self, active, device, reason):
        if active in self.objects and not self.connection.is_closed():
            self.change(device, "Device", State=FAILED, StateReason=(FAILED, reason))
            self.end(active, reason)

    def arrive(self, active, connection, device, access_point):
        config = self.add(self.new_path(f"{BASE}/IP4Config"), IP4Config={
            "AddressData": [{"address": GLib.Variant("s", "192.168.4.27"), "prefix": GLib.Variant("u", 24)}], "Gateway": "192.168.4.1"})
        self.change(device, "Device", State=READY, StateReason=(READY, 0), Ip4Config=config)
        if device == self.wifi:
            if self.makes_network(connection):
                access_point = self.add_network(self.identifier(connection), 100, "WPA2", 2412, 54)
                self.change(access_point, "AccessPoint", Mode=3)
            elif access_point == NOTHING:
                name = bytes(self.settings[connection]["802-11-wireless"]["ssid"].unpack()).decode()
                access_point = self.network(name) or self.add_network(name, 55, "WPA2", 2422, 65)
            self.change(device, "Device_Wireless", ActiveAccessPoint=access_point, Bitrate=self.get(access_point, "AccessPoint", "MaxBitrate"))
        self.change(active, "Connection_Active", State=ACTIVATED, Default=True, Ip4Config=config, SpecificObject=access_point)
        self.elect()

    def elect(self):
        """The cable comes before the wireless network, and one that this computer makes leads nowhere."""
        ready = [one for one in self.get(BASE, "NetworkManager", "ActiveConnections")
                 if self.get(one, "Connection_Active", "State") == ACTIVATED
                 and not self.makes_network(self.get(one, "Connection_Active", "Connection"))]
        ready.sort(key=lambda one: self.cable not in self.get(one, "Connection_Active", "Devices"))
        self.change(BASE, "NetworkManager", State=70 if ready else 20, Connectivity=(2 if self.wants_entry else 4) if ready else 1,
                    PrimaryConnection=ready[0] if ready else NOTHING)

    def end(self, active, reason=0):
        if active in self.asked:
            sender, connection = self.asked.pop(active)
            self.connection.call(sender, f"{BASE}/SecretAgent", f"{NAME}.SecretAgent", "CancelGetSecrets",
                                 GLib.Variant("(os)", (connection, "802-11-wireless-security")), None, 0, 1000, None, None)
        [device] = self.get(active, "Connection_Active", "Devices")
        self.change(active, "Connection_Active", State=DEACTIVATED)
        self.list_active([one for one in self.get(BASE, "NetworkManager", "ActiveConnections") if one != active])
        self.change(device, "Device", State=DISCONNECTED, StateReason=(DISCONNECTED, reason), ActiveConnection=NOTHING, Ip4Config=NOTHING)
        if device == self.wifi:
            mine = self.get(device, "Device_Wireless", "ActiveAccessPoint")
            self.change(device, "Device_Wireless", ActiveAccessPoint=NOTHING, Bitrate=0)
            if mine != NOTHING and self.get(mine, "AccessPoint", "Mode") == 3:
                self.gone(mine)
        self.elect()
        self.remove(active)

    def list_active(self, actives):
        self.change(BASE, "NetworkManager", ActiveConnections=actives)

    def Device_Reapply(self, path, *_, **__):
        self.report("reapply", self.get(path, "Device", "Interface"))

    def Device_Wireless_RequestScan(self, path, options, **_):
        names = [bytes(one).decode() for one in options.get("ssids", [])]
        self.report("scan", *names)
        # Those that do not say their name answer when they are called by it.
        for name in names:
            if name in self.hidden and not self.network(name):
                self.add_network(name, 60, self.hidden[name], 2422, 65)
        GLib.timeout_add(300, lambda: self.change(path, "Device_Wireless", LastScan=GLib.get_monotonic_time() // 1000) or False)

    def AgentManager_RegisterWithCapabilities(self, _path, name, _capabilities, sender, **_):
        self.agents[sender] = name
        self.report("agent", name)

    def AgentManager_Unregister(self, _path, sender, **_):
        self.agents.pop(sender, None)

    def written(self, path, short, name, value):
        if name != "WirelessEnabled" or self.refuses:
            return
        self.report("wifi", value)
        self.change(path, short, WirelessEnabled=value)
        if not self.wifi:
            return
        if not value:
            for active in self.get(BASE, "NetworkManager", "ActiveConnections"):
                if self.wifi in self.get(active, "Connection_Active", "Devices"):
                    self.end(active)
            for one in self.get(self.wifi, "Device_Wireless", "AccessPoints"):
                self.remove(one)
            self.change(self.wifi, "Device_Wireless", AccessPoints=[])
            self.change(self.wifi, "Device", State=UNAVAILABLE)
        else:
            self.change(self.wifi, "Device", State=DISCONNECTED)
            for network in NETWORKS:
                self.add_network(*network)

    def obey(self, command, *arguments):
        """"save NAME SECURITY", "join NAME", "leave", "strength NAME PERCENT", "network JSON", "gone NAME", "plug", "unplug",
        "refuse", "allow", "page" and "entered" for a network that wants the person to enter on a page, "check ADDRESS" for
        that page, "method NAME GROUP METHOD" and "pace MILLISECONDS"."""
        match command:
            case "save":
                self.save(arguments[0], arguments[1] if arguments[1] != "open" else None)
            case "join":
                connection = next(path for path in self.settings if self.identifier(path) == arguments[0])
                self.begin(connection, self.wifi, self.network(arguments[0]) or NOTHING, temporary=False)
            case "leave":
                for active in self.get(BASE, "NetworkManager", "ActiveConnections"):
                    self.end(active)
            case "strength":
                self.change(self.network(arguments[0]), "AccessPoint", Strength=int(arguments[1]))
            case "network":
                self.add_network(*json.loads(arguments[0]))
            case "gone":
                self.gone(self.network(arguments[0]))
            case "plug":
                self.change(self.cable, "Device_Wired", Carrier=True)
                if not any(self.identifier(path) == "Cabo" for path in self.settings):
                    self.keep({"connection": {"id": GLib.Variant("s", "Cabo"), "type": GLib.Variant("s", "802-3-ethernet")}})
                self.begin(next(path for path in self.settings if self.identifier(path) == "Cabo"), self.cable, NOTHING, temporary=False)
            case "unplug":
                self.end(self.get(self.cable, "Device", "ActiveConnection"))
                self.change(self.cable, "Device_Wired", Carrier=False)
                self.change(self.cable, "Device", State=UNAVAILABLE)
            case "refuse" | "allow":
                self.refuses = command == "refuse"
            case "page" | "entered":
                self.wants_entry = command == "page"
                self.elect()
            case "check":
                self.change(BASE, "NetworkManager", ConnectivityCheckUri=arguments[0])
            case "fail":
                self.failure = int(arguments[0])
            case "hide":
                self.hidden[arguments[0]] = arguments[1] if arguments[1] != "open" else None
            case "agent-owned":
                [path] = [one for one in self.settings if self.identifier(one) == arguments[0]]
                security = self.settings[path]["802-11-wireless-security"]
                security["psk-flags"] = GLib.Variant("u", 1)
                del security["psk"]
            case "method":
                [path] = [one for one in self.settings if self.identifier(one) == arguments[0]]
                self.settings[path].setdefault(arguments[1], {})["method"] = GLib.Variant("s", arguments[2])
                self.emit(path, f"{NAME}.Settings.Connection", "Updated", None)
            case "pace":
                self.pace = int(arguments[0])
            case _:
                raise AssertionError(f"Unknown order: {command}")
