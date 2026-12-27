#!/usr/bin/env python3
"""Opens a nested session to try the portals by hand, until its window is closed."""

from pathlib import Path

from portal_scene import PortalScene
from portal_services import CONSENT

APPLICATION = Path(__file__).with_name("demo_app.py")


def main():
    scene = PortalScene({**CONSENT, "FileChooser": "gtk"}, options=())
    try:
        for name, text in (("carta.txt", "Uma carta de exemplo.\n"), ("lista.txt", "Uma lista de exemplo.\n")):
            (scene.files / name).write_text(text)
        scene.open_window()
        scene.session.start("/usr/bin/python3", "-W", "ignore", APPLICATION, scene.files, private_home=True)
        print("Feche a janela do KWin para terminar.", flush=True)
        scene.session.launcher.wait()
    finally:
        scene.close()


if __name__ == "__main__":
    main()
