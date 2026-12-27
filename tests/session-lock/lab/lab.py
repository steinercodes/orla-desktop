"""The laboratory of spec 0010: a sandbox where the real locker can run without meeting the host's accounts.

Tests run entirely inside it. It has its own processes, network, home folder, account, password service and system
bus. The only things shared with the host are /usr and the project, both read-only, and the graphics card. Over /usr it
has the files of an installation of Orla, which "ctest --preset dev -R ^install" leaves in the build.
"""

import os
from pathlib import Path
import pwd
import subprocess
import sys
import tempfile

LAB = Path(__file__).resolve().parent
ROOT = LAB.parents[2]
STAGE = Path(os.environ.get("ORLA_BUILD_DIR", ROOT / "build/dev")) / "tests/session/stage/usr"
MARKER = Path("/run/orla-lock-lab")
ACCOUNT = "visitante"
FULL_NAME = "Visitante"
INSIDE_ROOT = Path("/orla")
OUTPUT = Path("/out")
HOST_DISPLAY = Path("/run/host-display")
PAM_DIRECTORIES = (Path("/etc/pam.d"), Path("/usr/lib/pam.d"))
GRAPHICS = ("/dev/dri", "/dev/nvidia0", "/dev/nvidiactl", "/dev/nvidia-modeset", "/dev/nvidia-uvm")


def is_inside():
    return MARKER.exists()


def problems():
    """Everything that would let a test reach the host. An empty list is required before any lock."""
    found = []

    def check(condition, description):
        if not condition:
            found.append(description)

    check(MARKER.exists() and Path("/proc/1/comm").read_text().strip() == "bwrap", "not inside the laboratory")
    check(pwd.getpwuid(os.getuid()).pw_name == ACCOUNT, "the account is not the test account")
    check([entry.name for entry in Path("/home").iterdir()] == [ACCOUNT], "other home folders are visible")
    expected = sorted(path.name for path in (INSIDE_ROOT / "tests/session-lock/lab/pam.d").iterdir())
    for directory in PAM_DIRECTORIES:
        check(sorted(path.name for path in directory.iterdir()) == expected, f"{directory} has other services")
        for path in directory.iterdir():
            rules = [line.split() for line in path.read_text().splitlines() if line and not line.startswith("#")]
            check(rules and all("pam_orla_lab.so" in rule[2] for rule in rules), f"{path} uses another module")
    for path in ("/etc/pam.conf", "/etc/shadow", "/run/faillock", "/run/systemd", "/var/run/dbus"):
        check(not Path(path).exists(), f"{path} is visible")
    interfaces = [line.split(":")[0].strip() for line in Path("/proc/net/dev").read_text().splitlines()[2:]]
    check(interfaces == ["lo"], "the network is reachable")
    return found


def _account_files(directory):
    uid, gid = os.getuid(), os.getgid()
    home = f"/home/{ACCOUNT}"
    (directory / "passwd").write_text(f"{ACCOUNT}:x:{uid}:{gid}:{FULL_NAME}:{home}:/bin/sh\n")
    (directory / "group").write_text(f"{ACCOUNT}:x:{gid}:\n")
    (directory / "nsswitch.conf").write_text("passwd: files\ngroup: files\nshadow: files\nhosts: files\n")
    (directory / "marker").write_text("Orla lock laboratory\n")


def command(arguments, files, output, display=None, hidden=()):
    """The bwrap command line. A display is only given for the demonstration, which needs a visible window.

    hidden: system files that the test should miss.
    """
    uid = os.getuid()
    runtime = f"/run/user/{uid}"
    home = f"/home/{ACCOUNT}"
    result = [
        "bwrap", "--unshare-all", "--die-with-parent", "--new-session", "--clearenv", "--hostname", "orla-lab",
        "--overlay-src", "/usr", "--overlay-src", STAGE, "--ro-overlay", "/usr", "--symlink", "usr/lib", "/lib", "--symlink", "usr/lib", "/lib64",
        "--symlink", "usr/bin", "/bin", "--symlink", "usr/bin", "/sbin",
        "--proc", "/proc", "--dev", "/dev", "--ro-bind", "/sys", "/sys",
        "--tmpfs", "/tmp", "--tmpfs", "/run", "--dir", "/var", "--dir", home,
        "--perms", "0700", "--dir", runtime, "--dir", "/run/dbus", "--dir", "/run/orla-lab",
        "--dir", "/etc", "--ro-bind-try", "/etc/fonts", "/etc/fonts",
        "--ro-bind", "/etc/ld.so.cache", "/etc/ld.so.cache", "--ro-bind-try", "/etc/localtime", "/etc/localtime",
        "--ro-bind", files / "marker", MARKER]
    for name in ("passwd", "group", "nsswitch.conf"):
        result += ["--ro-bind", files / name, f"/etc/{name}"]
    for directory in PAM_DIRECTORIES:
        result += ["--ro-bind", LAB / "pam.d", directory]
    for device in GRAPHICS:
        result += ["--dev-bind-try", device, device]
    for path in hidden:
        result += ["--ro-bind", "/dev/null", path]
    result += ["--ro-bind", ROOT, INSIDE_ROOT, "--bind", output, OUTPUT]
    if display:
        result += ["--ro-bind", display, HOST_DISPLAY]
    environment = {
        "PATH": "/usr/bin", "HOME": home, "USER": ACCOUNT, "LANG": "pt_BR.UTF-8", "XDG_RUNTIME_DIR": runtime,
        "PYTHONDONTWRITEBYTECODE": "1",
        "PYTHONPATH": f"{INSIDE_ROOT}/tests/support:{INSIDE_ROOT}/tests/session-lock/lab"}
    for name, value in environment.items():
        result += ["--setenv", name, value]
    return [str(part) for part in (*result, "--chdir", INSIDE_ROOT, "--", *arguments)]


def host_state():
    """What a leaking locker would change on the host: the lock mark of the session and failed password counts."""
    session = subprocess.run(["loginctl", "show-session", "auto", "-p", "Id", "-p", "LockedHint"],
                             capture_output=True, text=True).stdout
    tally = Path("/run/faillock")
    counts = {path.name: path.stat()[6:9] for path in tally.iterdir()} if tally.exists() else {}
    return session, counts


def run(arguments, output=None, **options):
    """Run a program inside the laboratory and return its exit code. Fails if the host noticed anything."""
    if not (STAGE / "share/plasma/shells/org.orla.shell").is_dir():
        raise AssertionError(f"There is no installation of Orla in {STAGE}")
    before = host_state()
    with tempfile.TemporaryDirectory(prefix="orla-lab-") as temporary:
        files, results = Path(temporary) / "files", output or Path(temporary) / "out"
        files.mkdir()
        results.mkdir(parents=True, exist_ok=True)
        _account_files(files)
        code = subprocess.run(command(arguments, files, results, **options)).returncode
    after = host_state()
    if after != before:
        raise AssertionError(f"The host changed during the test: {before} -> {after}")
    return code


def main(file, **options):
    """Entry point of every integration test: starts itself again inside the laboratory, where it really runs."""
    if is_inside():
        import unittest
        unittest.main(module="__main__")
    output = os.environ.get("ORLA_LAB_OUTPUT")
    path = INSIDE_ROOT / Path(file).resolve().relative_to(ROOT)
    sys.exit(run(["/usr/bin/python3", "-W", "ignore", path, *sys.argv[1:]], Path(output) if output else None, **options))
