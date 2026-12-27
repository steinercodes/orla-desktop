"""Programs that have to do with notices, for the tests.

Usage: notice_program.py gtk FILE    a notice of GIO, as those of GTK, with a button; it writes the chosen action there
       notice_program.py flood COUNT  as many as this, as fast as possible
       notice_program.py serve FILE   another server of the session, that writes the titles of what it gets
"""

from pathlib import Path
import sys

from gi.repository import Gio, GLib

NAME = "org.freedesktop.Notifications"
PATH = "/org/freedesktop/Notifications"
INTERFACE = f"""<node><interface name="{NAME}"><method name="Notify"><arg type="s" direction="in"/><arg type="u" direction="in"/>
<arg type="s" direction="in"/><arg type="s" direction="in"/><arg type="s" direction="in"/><arg type="as" direction="in"/>
<arg type="a{{sv}}" direction="in"/><arg type="i" direction="in"/><arg type="u" direction="out"/></method>
<method name="GetCapabilities"><arg type="as" direction="out"/></method><method name="GetServerInformation">
<arg type="s" direction="out"/><arg type="s" direction="out"/><arg type="s" direction="out"/><arg type="s" direction="out"/></method>
</interface></node>"""


def gtk(file):
    application = Gio.Application(application_id="org.example.Backup", flags=Gio.ApplicationFlags.DEFAULT_FLAGS)
    for name in ("open", "later"):
        action = Gio.SimpleAction.new(name, None)
        action.connect("activate", lambda one, _: (Path(file).write_text(one.get_name()), application.quit()))
        application.add_action(action)

    def activate(_):
        application.hold()
        notice = Gio.Notification.new("Cópia concluída")
        notice.set_body("1.204 arquivos guardados.")
        notice.set_default_action("app.open")
        notice.add_button("Mais tarde", "app.later")
        application.send_notification("backup", notice)
    application.connect("activate", activate)
    application.run([])


def flood(count):
    bus = Gio.bus_get_sync(Gio.BusType.SESSION)
    for i in range(int(count)):
        body = "palavra " * 2000
        bus.call(NAME, PATH, NAME, "Notify", GLib.Variant("(susssasa{sv}i)", (f"Programa {i % 150}", 0, "", f"Aviso {i}", body, [], {}, -1)),
                 None, Gio.DBusCallFlags.NONE, -1, None, None)
    bus.flush_sync()
    # The answer to one more means that the server got all of them.
    bus.call_sync(NAME, PATH, NAME, "GetCapabilities", None, None, Gio.DBusCallFlags.NONE, 60000)


def serve(file):
    def received(_connection, _sender, _path, _interface, method, arguments, invocation):
        if method != "Notify":
            invocation.return_value(GLib.Variant("(as)", ([],)) if method == "GetCapabilities"
                                    else GLib.Variant("(ssss)", ("Another", "Test", "1", "1.2")))
            return
        with open(file, "a", encoding="utf-8") as written:
            written.write(arguments[3] + "\n")
        invocation.return_value(GLib.Variant("(u)", (1,)))
    interface = Gio.DBusNodeInfo.new_for_xml(INTERFACE).interfaces[0]
    Gio.bus_own_name(Gio.BusType.SESSION, NAME, Gio.BusNameOwnerFlags.NONE,
                     lambda bus, _: bus.register_object(PATH, interface, received, None, None),
                     lambda *_: Path(file).touch(), None)
    GLib.MainLoop().run()


{"gtk": gtk, "flood": flood, "serve": serve}[sys.argv[1]](sys.argv[2])
