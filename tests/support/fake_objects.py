"""Objects of an invented D-Bus service, with the standard interfaces for properties and for the list of objects."""

from gi.repository import Gio, GLib


def variant(signature, value):
    return value if isinstance(value, GLib.Variant) else GLib.Variant(signature, value)


class FakeObjects:
    """"interfaces" is {interface: {"properties": {name: signature}, "methods": {name: (inputs, outputs)}}}. A method of the
    interface a.b.C is answered by "C_Name" of a subclass, which gets the path, the arguments and the sender."""

    interfaces = {}
    name = root = ""

    def __init__(self, connection):
        self.connection = connection
        self.objects = {}
        self.registrations = {}
        self.numbers = {}
        manager = ("<node><interface name='org.freedesktop.DBus.ObjectManager'><method name='GetManagedObjects'>"
                   "<arg type='a{oa{sa{sv}}}' direction='out'/></method></interface></node>")
        connection.register_object(self.root, Gio.DBusNodeInfo.new_for_xml(manager).interfaces[0], self.list_objects, None, None)
        self.owner = Gio.bus_own_name_on_connection(connection, self.name, Gio.BusNameOwnerFlags.NONE, None, None)

    def description(self, interface):
        parts = self.interfaces[interface]
        methods = "".join(
            f"<method name='{name}'>" + "".join(f"<arg type='{one}' direction='in'/>" for one in inputs)
            + "".join(f"<arg type='{one}' direction='out'/>" for one in outputs) + "</method>"
            for name, (inputs, outputs) in parts.get("methods", {}).items())
        properties = "".join(f"<property name='{name}' type='{signature}' access='readwrite'/>"
                             for name, signature in parts.get("properties", {}).items())
        return Gio.DBusNodeInfo.new_for_xml(f"<node><interface name='{interface}'>{methods}{properties}</interface></node>").interfaces[0]

    def new_path(self, prefix):
        self.numbers[prefix] = self.numbers.get(prefix, 0) + 1
        return f"{prefix}/{self.numbers[prefix]}"

    def emit(self, *signal):
        """What was on its way when the service ended reaches nobody."""
        if not self.connection.is_closed():
            self.connection.emit_signal(None, *signal)

    def add(self, path, **interfaces):
        """The keys are the last part of the name of each interface, with "_" for a point: Device_Wireless."""
        known = {self.full_name(short): values for short, values in interfaces.items()}
        self.objects[path] = {
            interface: {name: variant(self.interfaces[interface]["properties"][name], value) for name, value in values.items()}
            for interface, values in known.items()}
        self.registrations[path] = [
            self.connection.register_object(path, self.description(interface), self.answer, self.read, self.write)
            for interface in known]
        self.emit(self.root, "org.freedesktop.DBus.ObjectManager", "InterfacesAdded",
                                    GLib.Variant("(oa{sa{sv}})", (path, self.objects[path])))
        return path

    def full_name(self, short):
        return next(name for name in self.interfaces if name.endswith("." + short.replace("_", ".")))

    def remove(self, path):
        interfaces = list(self.objects.pop(path))
        for registration in self.registrations.pop(path):
            self.connection.unregister_object(registration)
        self.emit(self.root, "org.freedesktop.DBus.ObjectManager", "InterfacesRemoved",
                                    GLib.Variant("(oas)", (path, interfaces)))

    def change(self, path, short, **values):
        interface = self.full_name(short)
        news = {name: variant(self.interfaces[interface]["properties"][name], value) for name, value in values.items()}
        self.objects[path][interface].update(news)
        self.emit(path, "org.freedesktop.DBus.Properties", "PropertiesChanged",
                                    GLib.Variant("(sa{sv}as)", (interface, news, [])))

    def get(self, path, short, name):
        return self.objects[path][self.full_name(short)][name].unpack()

    def list_objects(self, _connection, _sender, _path, _interface, _method, _arguments, invocation):
        invocation.return_value(GLib.Variant("(a{oa{sa{sv}}})", (self.objects,)))

    def read(self, _connection, _sender, path, interface, name):
        return self.objects[path][interface][name]

    def write(self, _connection, _sender, path, interface, name, value):
        self.written(path, interface.rsplit(".", 1)[1], name, value.unpack())
        return True

    def written(self, path, short, name, value):
        """Another program set a property."""
        self.change(path, short, **{name: value})

    def answer(self, _connection, sender, path, interface, method, arguments, invocation):
        # The part of the name after the service itself: "Device_Wireless", or its last word.
        short = interface.removeprefix(self.name).lstrip(".").replace(".", "_") or interface.rsplit(".", 1)[1]
        try:
            result = getattr(self, f"{short}_{method}")(path, *arguments.unpack(), sender=sender, invocation=invocation)
        except FakeError as error:
            invocation.return_dbus_error(error.name, str(error))
            return
        if result is not LATER:
            outputs = self.interfaces[interface]["methods"][method][1]
            invocation.return_value(GLib.Variant(f"({''.join(outputs)})", result) if outputs else None)


# What a method returns when it answers with "invocation" by itself.
LATER = object()


class FakeError(Exception):
    def __init__(self, name, message="Invented error"):
        super().__init__(message)
        self.name = name
