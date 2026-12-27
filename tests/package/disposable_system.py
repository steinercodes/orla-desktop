"""A copy of this computer to install packages in. It is thrown away.

The programs see the real /usr and /etc and a copy of the list of packages, and everything that they write goes to a folder
of the test (overlays of bwrap). They are the administrator only in there: outside they are the person who runs the test, without the
buses, the network, the home or the disks of this computer.
"""

from pathlib import Path
import shutil
import subprocess
import tempfile
import time

HOOKS = Path("/usr/share/libalpm/hooks")
# Of the hooks that this computer has, those that answer to something that Orla installs. The others, such as the one that
# takes pictures of the disk, have nothing to do here.
WANTED_HOOKS = ("30-systemd-daemon-reload-user.hook", "gtk-update-icon-cache.hook", "update-desktop-database.hook")
SETTINGS = """[options]
Architecture = auto
SigLevel = Never
LocalFileSigLevel = Never
"""


class DisposableSystem:
    def __init__(self):
        self.folder = Path(tempfile.mkdtemp(prefix="orla-package-", dir="/tmp"))
        for name in ("usr", "etc"):
            (self.folder / name).mkdir()
            (self.folder / "work" / name).mkdir(parents=True)
        # Not a layer: the entries of the packages that are updated have to go away.
        shutil.copytree("/var/lib/pacman/local", self.folder / "list/local")
        (self.folder / "list/sync").mkdir()
        self.packages = self.folder / "packages"
        self.packages.mkdir()
        (self.packages / "pacman.conf").write_text(SETTINGS)

    def run(self, *command, check=True):
        """Returns what the program said."""
        layers = []
        for name in ("usr", "etc"):
            layers += ["--overlay-src", f"/{name}", "--overlay", self.folder / name, self.folder / "work" / name, f"/{name}"]
        unwanted = [hook for hook in HOOKS.glob("*.hook") if hook.name not in WANTED_HOOKS]
        hidden = [part for hook in unwanted for part in ("--symlink", "/dev/null", f"/etc/pacman.d/hooks/{hook.name}")]
        command_line = (
            ["bwrap", "--unshare-all", "--uid", "0", "--gid", "0", "--die-with-parent", "--new-session",
             # Only in there. pacman takes the network away from each hook.
             "--cap-add", "CAP_SYS_ADMIN", "--cap-add", "CAP_NET_ADMIN", "--dir", "/var", *layers,
             "--bind", self.folder / "list", "/var/lib/pacman",
             "--tmpfs", "/etc/pacman.d/hooks", *hidden, "--dir", "/var/cache/pacman/pkg", "--dir", "/var/log", "--dir", "/root",
             "--symlink", "usr/lib", "/lib", "--symlink", "usr/lib", "/lib64", "--symlink", "usr/bin", "/bin",
             "--proc", "/proc", "--dev", "/dev", "--tmpfs", "/run", "--tmpfs", "/tmp", "--ro-bind", self.packages, "/packages",
             "--clearenv", "--setenv", "PATH", "/usr/bin", "--setenv", "HOME", "/root", "--setenv", "LC_ALL", "C", *command])
        for _ in range(50):
            result = subprocess.run(command_line, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                    text=True, timeout=120)
            # The system takes a moment to let the layers of the program before go.
            if not (result.returncode and result.stdout.startswith("bwrap: ") and "resource busy" in result.stdout):
                break
            time.sleep(0.1)
        if check and result.returncode:
            raise AssertionError(f"{command} ended with {result.returncode}:\n{result.stdout}")
        return result.stdout

    def pacman(self, *arguments, **options):
        return self.run("pacman", "--config", "/packages/pacman.conf", "--noconfirm", *arguments, **options)

    def install(self, *packages):
        """Also for another version of a package that is there."""
        for package in packages:
            shutil.copy(package, self.packages)
            # The real folders are of the real administrator, whom nobody can be in there. Those that the package needs have
            # to be in the layer already.
            listed = subprocess.run(["bsdtar", "-tf", package], capture_output=True, text=True, check=True).stdout.splitlines()
            for path in (name for name in listed if name.startswith(("usr/", "etc/")) and name.endswith("/")):
                (self.folder / path).mkdir(parents=True, exist_ok=True)
        return self.pacman("-U", *(f"/packages/{package.name}" for package in packages))

    def changes(self):
        """The files that are not as in this computer."""
        return {str(path.relative_to(self.folder)) for name in ("usr", "etc") for path in (self.folder / name).rglob("*")
                if not path.is_dir()}

    def remove(self):
        # The system closes the folders where it works.
        for folder in (self.folder / "work").glob("*/work"):
            folder.chmod(0o700)
        shutil.rmtree(self.folder)
