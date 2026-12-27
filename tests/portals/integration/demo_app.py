"""A plain application that uses the portals, for trying them by hand. Started by demo.py."""

import os
from pathlib import Path
import sys

import gi

gi.require_version("Gtk", "4.0")
from gi.repository import Gdk, GLib, Gtk  # noqa: E402

from portal_client import ACCEPTED, folder  # noqa: E402
from portal_client import PortalClient  # noqa: E402
from portal_scene import StreamReader, delivered_file  # noqa: E402

REFRESH = 150  # Milliseconds between two looks at the answers and the received pictures.


class Demo(Gtk.Application):
    def __init__(self, files):
        super().__init__(application_id="org.orla.PortalDemo")
        self.files, self.client = files, PortalClient(os.environ["DBUS_SESSION_BUS_ADDRESS"])
        self.pending = []
        self.share = self.reader = None

    def do_activate(self):
        window = Gtk.ApplicationWindow(application=self, title="Aplicativo de teste", default_width=620,
                                       default_height=520)
        box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=8, margin_top=12, margin_bottom=12,
                      margin_start=12, margin_end=12)
        for text, action in (("Abrir um arquivo", self.open_file), ("Salvar um arquivo", self.save_file),
                             ("Pedir uma captura da tela", self.take_screenshot),
                             ("Compartilhar a tela ou uma janela", self.start_sharing),
                             ("Encerrar o compartilhamento", self.stop_sharing)):
            button = Gtk.Button(label=text)
            button.connect("clicked", lambda _, action=action: action())
            box.append(button)
        self.status = Gtk.Label(label="Escolha uma ação.", wrap=True, xalign=0)
        self.picture = Gtk.Picture(vexpand=True, content_fit=Gtk.ContentFit.CONTAIN)
        box.append(self.status)
        box.append(self.picture)
        window.set_child(box)
        window.present()
        GLib.timeout_add(REFRESH, self.refresh)

    def ask(self, request, accepted):
        self.status.set_text("Aguardando a sua resposta…")
        self.pending.append((request, accepted))

    def refresh(self):
        for entry in [entry for entry in self.pending if entry[0].reply]:
            self.pending.remove(entry)
            code, result = entry[0].reply
            if code == ACCEPTED:
                entry[1](result)
            else:
                self.status.set_text(f"Recusado ou cancelado. O aplicativo não recebeu nada (código {code}).")
        if self.share in self.client.closed_sessions:
            self.stop_receiving("O compartilhamento foi encerrado por você.")
        if self.reader:
            # A window that does not change sends a single picture.
            for path in self.reader.frames()[-1:]:
                try:
                    self.show(path)
                except GLib.Error:
                    continue  # Still being written.
                for old in self.reader.frames()[:-2]:
                    old.unlink()
        return True

    def show(self, path):
        self.picture.set_paintable(Gdk.Texture.new_from_filename(str(path)))

    def open_file(self):
        self.ask(self.client.open_file("Abrir", current_folder=folder(self.files)), self.opened)

    def opened(self, result):
        path = delivered_file({"uri": result["uris"][0]})
        self.status.set_text(f"Recebido: {path.name}\n{path.read_text(errors='replace')[:200]}")

    def save_file(self):
        self.ask(self.client.save_file("Salvar", current_folder=folder(self.files),
                                       current_name=GLib.Variant("s", "novo.txt")), self.saved)

    def saved(self, result):
        path = delivered_file({"uri": result["uris"][0]})
        path.write_text("Escrito pelo aplicativo de teste.\n")
        self.status.set_text(f"Salvo: {path.name}")

    def take_screenshot(self):
        self.ask(self.client.screenshot(), self.captured)

    def captured(self, result):
        path = delivered_file(result)
        self.status.set_text(f"Captura recebida: {path.name}")
        self.show(path)

    def start_sharing(self):
        self.stop_sharing()
        session = self.client.create_share()
        self.ask(self.client.start_share(session), lambda result: self.receive(session, result["streams"][0]))

    def receive(self, session, stream):
        self.share, self.reader = session, StreamReader(self.client, session, stream)
        self.picture.set_paintable(None)
        self.status.set_text("Recebendo as imagens abaixo. Encerre pelo aviso no canto ou pelo botão.")

    def stop_sharing(self):
        if self.share:
            self.client.close_share(self.share)
            self.stop_receiving("O compartilhamento foi encerrado pelo aplicativo.")

    def stop_receiving(self, text):
        if self.reader:
            self.reader.close()
        self.share = self.reader = None
        self.picture.set_paintable(None)
        self.status.set_text(text)


if __name__ == "__main__":
    demo = Demo(Path(sys.argv[1]))
    demo.run()
    demo.stop_sharing()
