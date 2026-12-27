#!/usr/bin/env python3
"""What the media of Orla uses while it plays, with ten thousand songs, and after many of them.

Not a test, because the numbers depend on the computer. In a nested session without a window, for about three minutes:
    python3 tests/shell/measure_player.py release
"""

import os
import subprocess
import time

import measure  # Chooses the build, from the first argument.
from pointer import Keyboard
from shell_scene import BUILD, ShellScene, wait_for
from simulated_services import SimulatedServices
import media_samples

NAME = "orla-player"
REST = 8
MANY = 10_000
ROUNDS = 5
SONGS = 40


def main():
    services = SimulatedServices()

    def prepare(session):
        media_samples.like_the_prototype(session.home, session.config)
        session.environment["HOME"] = str(session.home)
    scene = ShellScene(services=services, options=("--virtual", "--width", 1440, "--height", 900), prepare=prepare)
    session, keyboard = scene.session, Keyboard(scene.session)

    def windows():
        return [window for window in scene.windows() if window["name"] == NAME]

    def start(*files):
        started = time.monotonic()
        program = session.start(BUILD / "bin" / NAME, *files, private_home=True)
        wait_for(lambda: windows() and windows()[0]["active"], NAME, 60, 0.005)
        scene.place(windows()[0]["id"], 120, 160, 860, 580)
        return program, time.monotonic() - started

    def say(what, program):
        time.sleep(7)  # A pause gives the sound back after five seconds.
        others = [scene.shell_pid(), session.kwin_pid()] if hasattr(session, "kwin_pid") else [scene.shell_pid()]
        before = [measure.processor([one]) for one in (program.pid, *others)]
        time.sleep(REST)
        load = [100 * (measure.processor([one]) - was) / REST for one, was in zip((program.pid, *others), before)]
        own, whole = measure.memory(program.pid)
        print(f"{what}: {', '.join(f'{one:.1f} %' for one in load)} of a processor (media, shell); {own:.0f} MiB of its own, "
              f"{whole:.0f} with its part of what is shared", flush=True)

    def end(program):
        program.terminate()
        program.wait(10)
        wait_for(lambda: not windows(), "no window")

    try:
        home = session.home
        program, _ = start(home / "Músicas/Farol.ogg")
        say("a song", program)
        keyboard.press("space")
        say("the same, in a pause", program)
        keyboard.press("space")
        scene.in_window(windows()[0]["id"], "w.minimized = true")
        say("a song with the window minimized", program)
        end(program)
        program, _ = start(home / "Músicas/Farol.ogg")
        scene.in_window(windows()[0]["id"], "w.closeWindow()")
        wait_for(lambda: not windows(), "no window")
        say("a song without the window", program)
        program.terminate()
        program.wait(10)
        for size in ("1920x1080", "3840x2160"):
            film = home / f"Vídeos/{size}.mp4"
            subprocess.run(["ffmpeg", "-v", "error", "-nostdin", "-y", "-f", "lavfi", "-i", f"testsrc2=size={size}:rate=60:duration=20",
                            "-c:v", "libx264", "-preset", "ultrafast", "-pix_fmt", "yuv420p", film], check=True)
            program, _ = start(film)
            say(f"a video of {size}, 60 pictures in a second", program)
            end(program)
            film.unlink()

        program, _ = start(home / "Músicas/Farol.ogg")
        for turn in range(ROUNDS):
            for _ in range(SONGS):
                keyboard.press("next")
                time.sleep(0.15)
            say(f"after {SONGS * (turn + 1)} songs", program)
        end(program)

        for number in range(MANY):
            os.link(home / "Músicas/Farol.ogg", home / f"Músicas/Canção {number:05}.ogg")
        for _ in range(2):  # The first one may still wait for the disc.
            before = time.monotonic()
            program, seconds = start()
            wait_for(lambda: measure.processor([program.pid]) == (time.sleep(0.5), measure.processor([program.pid]))[1], "a rest", 120)
            print(f"with {MANY} songs it opens in {seconds:.2f} s; at rest after {time.monotonic() - before:.1f} s and "
                  f"{measure.processor([program.pid]):.2f} s of a processor")
            say(f"with {MANY} songs", program)
            end(program)
    finally:
        keyboard.close()
        scene.stop()
        services.close()


if __name__ == "__main__":
    main()
