#!/usr/bin/env python3
"""A program without a window, as those of GTK are, with the library that most of them use. It writes what is chosen."""

import gi

gi.require_version("Gtk", "3.0")
gi.require_version("AyatanaAppIndicator3", "0.1")
from gi.repository import AyatanaAppIndicator3 as Indicators, Gtk  # noqa: E402


def main():
    menu = Gtk.Menu()
    for name in ("Lançar âncora", "Recolher"):
        line = Gtk.MenuItem(label=name)
        line.connect("activate", lambda line: print("chosen", line.get_label(), flush=True))
        menu.append(line)
    menu.show_all()
    # An icon of a program that is installed, by its name.
    indicator = Indicators.Indicator.new("orla-test-tray", "Alacritty", Indicators.IndicatorCategory.APPLICATION_STATUS)
    indicator.set_status(Indicators.IndicatorStatus.ACTIVE)
    indicator.set_title("Barco de GTK")
    indicator.set_menu(menu)
    Gtk.main()


if __name__ == "__main__":
    main()
