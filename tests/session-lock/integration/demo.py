#!/usr/bin/env python3
"""Opens the laboratory in a window, to try the lock by hand. Close the window to end.

    python3 tests/session-lock/integration/demo.py

It only accepts the test password. The real account, its password and its session are out of reach.
"""

import os
from pathlib import Path
import signal
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "lab"))
import lab  # noqa: E402

INSIDE = lab.INSIDE_ROOT / "tests/session-lock/integration/demo.py"


def inside():
    from lab_session import ASK_PASSWORD, LabSession, TEST_PASSWORD, script
    from lock_case import CLIENTS, Program, greeter

    DELAY = ("fail-delay-us", 2_000_000)
    QUESTION = ("ask-visible", "Código de uso único: ", "736251")
    with LabSession(display=lab.HOST_DISPLAY) as session:
        window = Program(session, "qml6", CLIENTS / "Demo.qml")
        print(f"Senha de teste: {TEST_PASSWORD}\nFeche a janela do KWin para terminar.", flush=True)
        done = 0
        while session.kwin.poll() is None and window.process.poll() is None:
            commands = [line.split()[-1] for line in window.output().splitlines() if "COMMAND" in line]
            for command in commands[done:]:
                questions = (QUESTION,) if command == "question" else ()
                session.set_password_script(script(ASK_PASSWORD, *questions, DELAY))
                session.lock()
                if command == "crash":
                    time.sleep(5)
                    if greeter():
                        os.kill(greeter(), signal.SIGKILL)
            done = len(commands)
            time.sleep(0.1)


def main():
    if lab.is_inside():
        return inside()
    display = Path(os.environ["XDG_RUNTIME_DIR"]) / os.environ["WAYLAND_DISPLAY"]
    return lab.run(["/usr/bin/python3", "-W", "ignore", INSIDE], display=display)


if __name__ == "__main__":
    sys.exit(main())
