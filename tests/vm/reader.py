"""Runs inside the machine, in the session of the person: what a screen reader finds in a program, as JSON.

    python3 reader.py PROGRAM
"""

import json
import sys

import gi

gi.require_version("Atspi", "2.0")
from gi.repository import Atspi  # noqa: E402

found = []


def look(item):
    if item is None:
        return
    states = item.get_state_set()
    if states.contains(Atspi.StateType.SHOWING):
        place = item.get_extents(Atspi.CoordType.WINDOW)
        found.append({"role": item.get_role_name(), "name": item.get_name(), "description": item.get_description(), "x": place.x, "y": place.y, "width": place.width, "height": place.height,
                      "enabled": states.contains(Atspi.StateType.ENABLED), "focused": states.contains(Atspi.StateType.FOCUSED)})
    for index in range(min(item.get_child_count(), 200)):
        look(item.get_child_at_index(index))


Atspi.init()
desktop = Atspi.get_desktop(0)
for index in range(desktop.get_child_count()):
    program = desktop.get_child_at_index(index)
    if program and sys.argv[1] in (program.get_name() or ""):
        look(program)
print(json.dumps(found))
