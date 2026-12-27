"""Changes the simulated monitors of a nested session with kscreen-doctor."""

import subprocess


def configure(session, *settings):
    """The environment decides which compositor is changed."""
    environment = {**session.environment, "KSCREEN_BACKEND_INPROCESS": "1"}
    if not environment["WAYLAND_DISPLAY"].startswith("orla-dev-"):
        raise AssertionError("Refusing to change monitors outside a nested session")
    result = subprocess.run(["kscreen-doctor", *settings], env=environment, capture_output=True, text=True, timeout=15)
    if result.returncode or "Unable" in result.stdout + result.stderr:
        raise AssertionError(f"kscreen-doctor {settings}: {result.stdout}{result.stderr}")
