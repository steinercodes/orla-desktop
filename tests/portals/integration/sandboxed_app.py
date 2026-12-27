"""Runs inside bwrap: asks for one thing and reports what it got and everything it can reach. Not a test by itself.

Usage: sandboxed_app.py ADDRESS open|save FOLDER    a file, that a person chooses
       sandboxed_app.py ADDRESS notice PICTURE      a notice with buttons; it goes on until somebody answers or removes it
       sandboxed_app.py ADDRESS link ADDRESS        a page, in another application
       sandboxed_app.py ADDRESS awake SECONDS       the monitors on, for this long
"""

import json
from pathlib import Path
import sys
import time
from urllib.parse import unquote, urlparse

from gi.repository import Gio, GLib

from portal_client import PortalClient, folder as folder_option


def attempt(action):
    try:
        return action()
    except OSError as error:
        return type(error).__name__


def use_file(client, task, folder):
    # Naming a folder gives no access to it: the user still chooses.
    where = {"current_folder": folder_option(folder)}
    request = client.open_file("Sandboxed open", **where) if task == "open" else (
        client.save_file("Sandboxed save", **where))
    code, result = request.wait(30)
    uris = result.get("uris", [])
    report = {"code": code, "uris": uris}
    if uris:
        path = Path(unquote(urlparse(uris[0]).path))
        if task == "open":
            report["content"] = attempt(path.read_text)
        else:
            report["written"] = attempt(lambda: path.write_text("written in the sandbox"))
        report["beside"] = attempt(lambda: sorted(entry.name for entry in path.parent.iterdir()))
        report["neighbour"] = attempt(lambda: (path.parent / "neighbour.txt").read_text())
        report["documents"] = attempt(lambda: sorted(entry.name for entry in path.parent.parent.iterdir()))
    report["real_folder"] = attempt(lambda: sorted(entry.name for entry in Path(folder).iterdir()))
    return report


def notify(client, picture):
    heard = client.follow("Notification", "ActionInvoked")
    text = lambda value: GLib.Variant("s", value)  # noqa: E731
    icon = Gio.BytesIcon.new(GLib.Bytes.new(Path(picture).read_bytes()))
    notice = {
        "title": text("Reunião às 15h"), "body": text("Sala <b>azul</b>, com a equipe."), "icon": icon.serialize(),
        "default-action": text("show"), "default-action-target": text("meeting-7"),
        "buttons": GLib.Variant("aa{sv}", [{"label": text("Entrar"), "action": text("join"), "target": text("azul")},
                                           {"label": text("Depois"), "action": text("later")}]),
    }
    client.call("Notification", "AddNotification", "sa{sv}", "meeting", notice)
    client.call("Notification", "AddNotification", "sa{sv}", "other", {"title": text("Este sai logo")})
    client.call("Notification", "RemoveNotification", "s", "other")
    deadline = time.monotonic() + 30
    while not heard and time.monotonic() < deadline:
        client.listen()
        time.sleep(0.02)
    return {"heard": heard}


def open_link(client, address):
    code, _ = client.request("OpenURI", "OpenURI", "ss", "", address, ask=GLib.Variant("b", True)).wait(30)
    return {"code": code}


def stay_awake(client, seconds):
    client.request("Inhibit", "Inhibit", "su", "", 8, reason=GLib.Variant("s", "Um filme"))
    time.sleep(float(seconds))
    return {}


def main():
    address, task, what = sys.argv[1:]
    client = PortalClient(address)
    work = {"open": use_file, "save": use_file, "notice": notify, "link": open_link, "awake": stay_awake}[task]
    print(json.dumps(work(client, task, what) if work is use_file else work(client, what)), flush=True)


main()
