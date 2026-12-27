"""A labelled stand-in for a Flatpak application: bwrap with the files that identify one.

It has its own file system, without the project, the home folder or the runtime directory. It does not replace a
test with a real Flatpak.
"""

import json
from pathlib import Path
import subprocess

INTEGRATION = Path(__file__).resolve().parent
INSTANCE = "1000001"


class SandboxedApp:
    def __init__(self, scene, app_id, *arguments):
        runtime = scene.runtime.path
        instance = runtime / ".flatpak" / INSTANCE
        instance.mkdir(parents=True, exist_ok=True)
        info = scene.session.home / "test-flatpak-info"
        info.write_text(f"# Orla test fixture, not a real Flatpak\n[Application]\nname={app_id}\n"
                        f"[Instance]\ninstance-id={INSTANCE}\n")
        bus = scene.session.bus.partition("path=")[2].partition(",")[0]
        # As in a Flatpak: at the usual place, but with only what was given to this application.
        documents = runtime / "doc"
        with open(instance / "bwrapinfo.json", "wb") as status:
            self.process = subprocess.Popen(
                ["bwrap", "--unshare-all", "--die-with-parent", "--new-session", "--clearenv",
                 "--info-fd", str(status.fileno()),
                 "--ro-bind", "/usr", "/usr", "--symlink", "usr/lib", "/lib", "--symlink", "usr/lib", "/lib64",
                 "--symlink", "usr/bin", "/bin", "--proc", "/proc", "--dev", "/dev", "--tmpfs", "/tmp",
                 "--ro-bind", str(info), "/.flatpak-info",
                 "--ro-bind", str(INTEGRATION / "portal_client.py"), "/app/portal_client.py",
                 "--ro-bind", str(INTEGRATION / "sandboxed_app.py"), "/app/sandboxed_app.py",
                 "--ro-bind", bus, "/run/test-bus",
                 "--bind", str(documents / "by-app" / app_id), str(documents),
                 "--setenv", "PATH", "/usr/bin", "--setenv", "PYTHONDONTWRITEBYTECODE", "1",
                 "/usr/bin/python3", "-W", "ignore", "/app/sandboxed_app.py", "unix:path=/run/test-bus", *arguments],
                pass_fds=[status.fileno()], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

    def report(self):
        output, errors = self.process.communicate(timeout=30)
        if self.process.returncode != 0:
            raise AssertionError(f"The sandboxed application failed: {errors}")
        return json.loads(output)

    def close(self):
        if self.process.poll() is None:
            self.process.kill()
        self.process.communicate()
