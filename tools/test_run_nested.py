"""Test launcher safety and argument handling without launching a compositor."""

import fcntl
import json
import os
from pathlib import Path
import shutil
import stat
import subprocess
import tempfile
import unittest
import xml.etree.ElementTree as ElementTree


LAUNCHER = Path(__file__).with_name("run-nested.sh")
BUS_CONFIG = Path(__file__).with_name("nested-session-bus.conf")
FLAGS = (
    "wayland-display", "socket", "width", "height", "no-lockscreen",
    "no-global-shortcuts", "no-kactivities", "exit-with-session",
)
SERVICES = ("PULSE_SERVER", "PULSE_RUNTIME_PATH", "PIPEWIRE_REMOTE", "PIPEWIRE_RUNTIME_DIR", "DBUS_SYSTEM_BUS_ADDRESS")


class NestedLauncherTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory(prefix="orla-nested-test-")
        self.addCleanup(self.directory.cleanup)
        self.root = Path(self.directory.name)
        self.project = self.root / "project"
        (self.project / "tools").mkdir(parents=True)
        self.script = self.project / "tools" / LAUNCHER.name
        shutil.copy2(LAUNCHER, self.script)
        if BUS_CONFIG.exists():
            shutil.copy2(BUS_CONFIG, self.script.parent)
        self.runtime = self.root / "runtime"
        self.runtime.mkdir()
        # A socket inode is enough for preflight; no listener or compositor is needed.
        os.mknod(self.runtime / "wayland-parent", stat.S_IFSOCK | 0o600)
        self.bin = self.root / "bin"
        self.bin.mkdir()
        self.log = self.root / "launch.json"
        self.make_executable(
            "kwin_wayland",
            """#!/usr/bin/env python3
import json
import os
import sys
from pathlib import Path
if "--help" in sys.argv:
    print(os.environ["MOCK_KWIN_HELP"])
else:
    Path(os.environ["MOCK_LOG"]).write_text(json.dumps({
        "args": sys.argv[1:], "env": dict(os.environ)
    }))
""",
        )
        self.make_executable(
            "dbus-run-session",
            '#!/usr/bin/env bash\n'
            'if [[ "$1" == --config-file=* ]]; then export MOCK_BUS_CONFIG="${1#*=}"; shift; fi\n'
            '[[ "$1" == "--" ]] || exit 1\nshift\n'
            'export DBUS_SESSION_BUS_ADDRESS=mock-private-bus\nexec "$@"\n',
        )
        self.env = {
            **os.environ,
            "PATH": f"{self.bin}:{os.environ['PATH']}",
            "XDG_RUNTIME_DIR": str(self.runtime),
            "WAYLAND_DISPLAY": "wayland-parent",
            "XDG_CONFIG_HOME": str(self.root / "host-config"),
            "DBUS_SESSION_BUS_ADDRESS": "mock-host-bus",
            "KDE_FULL_SESSION": "true",
            # As when it runs inside of an installed Orla.
            "ORLA_COMPOSITOR_CONFIG": str(self.root / "host-config/orla/compositor"),
            "ORLA_HEARTBEAT": "6",
            "MOCK_LOG": str(self.log),
            "MOCK_KWIN_HELP": "\n".join(f"  --{flag}" for flag in FLAGS),
        }
        if os.geteuid() == 0:
            self.skipTest("Launcher intentionally rejects root.")

    def make_executable(self, name, contents):
        path = self.bin / name
        path.write_text(contents)
        path.chmod(0o700)
        return path

    def run_launcher(self, *args, env=None):
        return subprocess.run(
            ["bash", str(self.script), *args],
            env=self.env if env is None else env,
            capture_output=True, text=True, timeout=10, check=False,
        )

    def assert_no_launch(self):
        self.assertFalse(self.log.exists())
        self.assertFalse((self.project / ".orla-dev").exists())

    def assert_unset(self, env, *names):
        # Report names only: assertNotIn would dump the whole environment to the log.
        self.assertEqual([name for name in names if name in env], [])

    def test_preflight_does_not_launch_or_create_state(self):
        result = self.run_launcher("--check")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Preflight passed", result.stdout)
        self.assert_no_launch()

    def test_window_has_separate_state_and_passes_safe_arguments(self):
        result = self.run_launcher("--width", "2560", "--height", "1080")
        self.assertEqual(result.returncode, 0, result.stderr)
        payload = json.loads(self.log.read_text())
        args, env = payload["args"], payload["env"]
        self.assertEqual(args[args.index("--wayland-display") + 1], "wayland-parent")
        self.assertEqual(args[args.index("--width") + 1], "2560")
        self.assertEqual(args[args.index("--height") + 1], "1080")
        self.assertTrue(args[args.index("--socket") + 1].startswith("orla-dev-"))
        for flag in ("--replace", "--drm"):
            self.assertNotIn(flag, args)
        for flag in ("--no-lockscreen", "--no-global-shortcuts"):
            self.assertIn(flag, args)
        self.assertEqual(env["DBUS_SESSION_BUS_ADDRESS"], "mock-private-bus")
        self.assert_unset(env, "KDE_FULL_SESSION")
        self.assert_unset(env, "ORLA_COMPOSITOR_CONFIG")
        self.assert_unset(env, "ORLA_HEARTBEAT")
        self.assertEqual(env["ORLA_SERVICE_MODE"], "mock")
        self.assertEqual(env["WAYLAND_DISPLAY"], "wayland-parent")
        for variable in ("XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_CACHE_HOME", "XDG_STATE_HOME"):
            isolated = Path(env[variable])
            self.assertTrue(isolated.is_dir())
            self.assertTrue(isolated.is_relative_to(self.project / ".orla-dev"))
        self.assertFalse(Path(self.env["XDG_CONFIG_HOME"]).exists())
        first_socket = args[args.index("--socket") + 1]
        second = self.run_launcher()
        self.assertEqual(second.returncode, 0, second.stderr)
        second_args = json.loads(self.log.read_text())["args"]
        self.assertNotEqual(first_socket, second_args[second_args.index("--socket") + 1])

    def test_does_not_leak_host_x11_display(self):
        # A Qt client that fails on Wayland must not fall back to the host X server.
        env = {**self.env, "DISPLAY": ":99", "XAUTHORITY": str(self.root / "host-xauth")}
        result = self.run_launcher(env=env)
        self.assertEqual(result.returncode, 0, result.stderr)
        launched = json.loads(self.log.read_text())["env"]
        self.assert_unset(launched, "DISPLAY", "XAUTHORITY")

    def test_private_bus_cannot_activate_host_services(self):
        # Activated portals inherit the host display and would show dialogs outside the nested window.
        result = self.run_launcher()
        self.assertEqual(result.returncode, 0, result.stderr)
        config = Path(json.loads(self.log.read_text())["env"].get("MOCK_BUS_CONFIG", "missing"))
        self.assertTrue(config.is_file(), "No dedicated bus configuration was used")
        elements = {element.tag: (element.text or "").strip()
                    for element in ElementTree.parse(config).getroot().iter()}
        self.assertEqual(elements["type"], "session")
        # unix:runtime=yes would collide with the host bus socket in XDG_RUNTIME_DIR.
        self.assertEqual(elements["listen"], "unix:tmpdir=/tmp")
        for activation in ("servicedir", "standard_session_servicedirs", "include", "includedir"):
            self.assertNotIn(activation, elements)

    def test_follows_system_keyboard_layout_when_supported(self):
        self.assertEqual(self.run_launcher().returncode, 0)
        self.assertNotIn("--locale1", json.loads(self.log.read_text())["args"])
        help_text = self.env["MOCK_KWIN_HELP"] + "\n  --locale1  Read the layout from locale1"
        self.assertEqual(self.run_launcher(env={**self.env, "MOCK_KWIN_HELP": help_text}).returncode, 0)
        self.assertIn("--locale1", json.loads(self.log.read_text())["args"])

    def test_rejects_missing_parent_socket(self):
        result = self.run_launcher(env={**self.env, "WAYLAND_DISPLAY": "missing"})
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Parent Wayland socket", result.stderr)
        self.assert_no_launch()

    def test_rejects_unsupported_argument(self):
        result = self.run_launcher("--replace")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Unsupported argument", result.stderr)
        self.assert_no_launch()

    def test_rejects_incompatible_kwin(self):
        flags = "\n".join(f"  --{flag}" for flag in FLAGS if flag != "socket")
        result = self.run_launcher(env={**self.env, "MOCK_KWIN_HELP": flags})
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("--socket", result.stderr)
        self.assert_no_launch()

    def test_rejects_invalid_dimensions(self):
        result = self.run_launcher("--width", "-1")
        self.assertNotEqual(result.returncode, 0)
        self.assert_no_launch()

    def test_passes_valid_client_path(self):
        client = self.make_executable("test-client", "#!/bin/sh\nexit 0\n")
        result = self.run_launcher("--client", str(client))
        self.assertEqual(result.returncode, 0, result.stderr)
        args = json.loads(self.log.read_text())["args"]
        # Through a program that gives it its services.
        started = Path(args[args.index("--exit-with-session") + 1])
        self.assertEqual(started.name, "client.sh")
        self.assertIn(f"exec {client}\n", started.read_text())

    def services_of_client(self, *arguments, env=None):
        """The services that a program of the session gets, and those of KWin."""
        client = self.make_executable("client", "#!/usr/bin/env bash\nenv > \"$MOCK_LOG.client\"\n")
        result = self.run_launcher("--client", str(client), *arguments, env=env)
        self.assertEqual(result.returncode, 0, result.stderr)
        payload = json.loads(self.log.read_text())
        started = payload["args"][payload["args"].index("--exit-with-session") + 1]
        # KWin gives its own environment to it.
        subprocess.run([started], env=payload["env"], check=True, timeout=10)
        found = dict(line.split("=", 1) for line in Path(f"{self.log}.client").read_text().splitlines() if "=" in line)
        return tuple({name: values[name] for name in SERVICES if name in values} for values in (found, payload["env"]))

    def test_no_service_by_default(self):
        host = {**self.env, **{name: "unix:path=/host" for name in SERVICES}}
        client, kwin = self.services_of_client(env=host)
        self.assertEqual(set(client), set(SERVICES))
        for name, address in client.items():
            self.assertIn(str(self.project / ".orla-dev"), address, name)
            self.assertTrue(address.endswith("/no-service"), name)
        # KWin reads the keyboard layout there.
        self.assertEqual(kwin["DBUS_SYSTEM_BUS_ADDRESS"], "unix:path=/host")

    def test_simulated_services(self):
        support = self.project / "tests/support"
        support.mkdir(parents=True)
        (support / "simulated_services.py").write_text(
            "import sys\nfor name in ('PULSE_SERVER', 'PULSE_RUNTIME_PATH', 'PIPEWIRE_REMOTE', 'PIPEWIRE_RUNTIME_DIR',\n"
            "             'DBUS_SYSTEM_BUS_ADDRESS'):\n    print(f'{name}=simulated')\n"
            "print('ORLA_SERVICE_MODE=mock')\nprint(flush=True)\nsys.stdin.read()\n")
        client, kwin = self.services_of_client("--services", "simulated")
        self.assertEqual(client, dict.fromkeys(SERVICES, "simulated"))
        self.assertNotIn("DBUS_SYSTEM_BUS_ADDRESS", kwin)

    def test_simulated_services_that_do_not_start(self):
        support = self.project / "tests/support"
        support.mkdir(parents=True)
        for answer in ("raise SystemExit(1)", "print('LD_PRELOAD=/tmp/x')", "print('ORLA_SERVICE_MODE=host')"):
            with self.subTest(answer=answer):
                (support / "simulated_services.py").write_text(answer + "\n")
                result = self.run_launcher("--services", "simulated")
                self.assertNotEqual(result.returncode, 0)
                self.assertIn("simulated services", result.stderr)
                self.assertFalse(self.log.exists())

    def test_services_of_the_caller(self):
        given = {name: f"given-{name}" for name in SERVICES}
        client, _ = self.services_of_client("--services", "inherited", env={**self.env, **given})
        self.assertEqual(client, given)
        result = self.run_launcher("--client", "/usr/bin/true", "--services", "inherited",
                                   env={name: value for name, value in self.env.items() if name != "PIPEWIRE_REMOTE"})
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("did not say where its services are", result.stderr)

    def test_services_of_the_computer(self):
        """Only when somebody asks for them."""
        host = {name: value for name, value in self.env.items() if name not in SERVICES}
        client, _ = self.services_of_client("--services", "host", env=host)
        self.assertEqual(client, {})
        result = self.run_launcher("--services", "real")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Services are none, simulated, inherited or host", result.stderr)

    def test_plugins_and_xwayland_are_off_by_default(self):
        env = {**self.env, "QT_PLUGIN_PATH": "/host/plugins",
               "MOCK_KWIN_HELP": self.env["MOCK_KWIN_HELP"] + "\n  --xwayland  Start a rootless Xwayland"}
        self.assertEqual(self.run_launcher(env=env).returncode, 0)
        payload = json.loads(self.log.read_text())
        self.assert_unset(payload["env"], "QT_PLUGIN_PATH")
        self.assertNotIn("--xwayland", payload["args"])

    def test_loads_plugins_only_from_the_project(self):
        plugins = self.project / "tests" / "plugins"
        plugins.mkdir(parents=True)
        result = self.run_launcher("--plugin-path", str(plugins))
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(json.loads(self.log.read_text())["env"]["QT_PLUGIN_PATH"], str(plugins))

    def test_rejects_directories_outside_the_project(self):
        outside = self.root / "project-lookalike"
        outside.mkdir()
        link = self.project / "link"
        link.symlink_to(outside)
        joined = self.project / "one:two"
        joined.mkdir()
        options = {"--plugin-path": "Plugin path", "--data-path": "Data path", "--qml-path": "QML path", "--defaults": "Defaults"}
        for option, name in options.items():
            for path in (outside, link, joined, self.project / "missing", self.script):
                with self.subTest(option=option, path=path.name):
                    result = self.run_launcher(option, str(path))
                    self.assertNotEqual(result.returncode, 0)
                    self.assertIn(name, result.stderr)
                    self.assert_no_launch()

    def test_profile_stays_for_the_next_session(self):
        self.assertEqual(self.run_launcher("--profile", "orla").returncode, 0)
        profile = self.project / ".orla-dev/profile.orla"
        self.assertEqual(json.loads(self.log.read_text())["env"]["XDG_CONFIG_HOME"], str(profile / "config"))
        (profile / "config/kept").write_text("value")
        self.assertEqual(self.run_launcher("--profile", "orla").returncode, 0)
        self.assertEqual((profile / "config/kept").read_text(), "value")
        self.assertEqual(stat.S_IMODE(profile.stat().st_mode), 0o700)

    def test_profile_is_used_by_one_session_at_a_time(self):
        profile = self.project / ".orla-dev/profile.orla"
        profile.mkdir(parents=True)
        descriptor = os.open(profile, os.O_RDONLY)
        self.addCleanup(os.close, descriptor)
        fcntl.flock(descriptor, fcntl.LOCK_EX)
        result = self.run_launcher("--profile", "orla")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Another session", result.stderr)
        self.assertFalse(self.log.exists())

    def test_profile_cannot_leave_its_directory(self):
        for name in ("..", "a/b", "", "-x", "A", "a" * 32):
            with self.subTest(name=name):
                result = self.run_launcher("--profile", name)
                self.assertEqual((result.returncode == 0), name == "")
        self.log.unlink()
        (self.project / ".orla-dev/profile.link").symlink_to(self.root)
        self.assertNotEqual(self.run_launcher("--profile", "link").returncode, 0)
        self.assertFalse(self.log.exists())

    def test_defaults_come_after_the_settings_of_the_session(self):
        defaults = self.project / "defaults"
        defaults.mkdir()
        (defaults / "kwinrc").write_text("default")
        env = self.env | {"XDG_CONFIG_DIRS": "/some/xdg:/etc/xdg"}
        self.assertEqual(self.run_launcher("--profile", "orla", "--defaults", str(defaults), env=env).returncode, 0)
        environment = json.loads(self.log.read_text())["env"]
        self.assertEqual(environment["XDG_CONFIG_DIRS"], f"{defaults}:/some/xdg:/etc/xdg")
        self.assertEqual(list(Path(environment["XDG_CONFIG_HOME"]).iterdir()), [])  # Nothing is copied.
        del env["XDG_CONFIG_DIRS"]
        self.assertEqual(self.run_launcher("--defaults", str(defaults), env=env).returncode, 0)
        self.assertEqual(json.loads(self.log.read_text())["env"]["XDG_CONFIG_DIRS"], f"{defaults}:/etc/xdg")

    def test_data_and_modules_of_the_project(self):
        data, modules = self.project / "share", self.project / "qml"
        data.mkdir()
        modules.mkdir()
        env = self.env | {"XDG_DATA_DIRS": "/some/share"}
        self.assertEqual(self.run_launcher("--data-path", str(data), "--qml-path", str(modules), env=env).returncode, 0)
        environment = json.loads(self.log.read_text())["env"]
        self.assertEqual(environment["XDG_DATA_DIRS"], f"{data}:/some/share")
        self.assertEqual(environment["QML_IMPORT_PATH"], str(modules))
        del env["XDG_DATA_DIRS"]
        self.assertEqual(self.run_launcher("--data-path", str(data), env=env).returncode, 0)
        environment = json.loads(self.log.read_text())["env"]
        self.assertEqual(environment["XDG_DATA_DIRS"], f"{data}:/usr/local/share:/usr/share")
        self.assert_unset(environment, "QML_IMPORT_PATH")

    def test_private_home_is_optional(self):
        self.assertEqual(self.run_launcher().returncode, 0)
        self.assertNotIn(".orla-dev", json.loads(self.log.read_text())["env"]["HOME"])
        self.assertEqual(self.run_launcher("--private-home").returncode, 0)
        environment = json.loads(self.log.read_text())["env"]
        self.assertEqual(environment["HOME"], str(Path(environment["XDG_CONFIG_HOME"]).parent / "home"))
        self.assertTrue(Path(environment["HOME"]).is_dir())

    def test_global_shortcuts_need_an_explicit_option(self):
        self.assertEqual(self.run_launcher().returncode, 0)
        self.assertIn("--no-global-shortcuts", json.loads(self.log.read_text())["args"])
        self.assertEqual(self.run_launcher("--global-shortcuts").returncode, 0)
        arguments = json.loads(self.log.read_text())["args"]
        self.assertNotIn("--no-global-shortcuts", arguments)
        self.assertIn("--no-lockscreen", arguments)

    def test_simulated_monitors(self):
        env = self.env_with_flags("output-count", "virtual", "scale")
        self.assertEqual(self.run_launcher(env=env).returncode, 0)
        arguments = json.loads(self.log.read_text())["args"]
        for flag in ("--output-count", "--virtual", "--scale"):
            self.assertNotIn(flag, arguments)
        self.assertEqual(self.run_launcher("--outputs", "2", env=env).returncode, 0)
        arguments = json.loads(self.log.read_text())["args"]
        self.assertEqual(arguments[arguments.index("--output-count") + 1], "2")
        self.assertIn("--wayland-display", arguments)

    def test_virtual_mode_opens_no_window_in_the_parent(self):
        client = self.make_executable("test-client", "#!/bin/sh\nexit 0\n")
        result = self.run_launcher("--virtual", "--scale", "1.25", "--client", str(client),
                                   env=self.env_with_flags("virtual", "scale"))
        self.assertEqual(result.returncode, 0, result.stderr)
        arguments = json.loads(self.log.read_text())["args"]
        self.assertIn("--virtual", arguments)
        self.assertNotIn("--wayland-display", arguments)
        self.assertEqual(arguments[arguments.index("--scale") + 1], "1.25")
        self.assertIn("--no-lockscreen", arguments)

    def test_rejects_unsafe_monitor_options(self):
        client = str(self.make_executable("test-client", "#!/bin/sh\nexit 0\n"))
        env = self.env_with_flags("output-count", "virtual", "scale")
        rejected = {
            # Nothing would show or end an invisible session without a client.
            "Virtual mode needs a client": ("--virtual",),
            # A windowed KWin takes the scale of the parent and ignores this one.
            "only be set in virtual mode": ("--scale", "1.5"),
            "between 1 and 3": ("--outputs", "0"),
            "Outputs must": ("--outputs", "4"),
            "Scale must": ("--virtual", "--client", client, "--scale", "0"),
        }
        for message, arguments in rejected.items():
            with self.subTest(arguments=arguments):
                result = self.run_launcher(*arguments, env=env)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn(message, result.stderr)
                self.assert_no_launch()

    def test_monitor_options_need_support_from_kwin(self):
        client = str(self.make_executable("test-client", "#!/bin/sh\nexit 0\n"))
        for flag, arguments in (("output-count", ("--outputs", "2")), ("virtual", ("--virtual", "--client", client))):
            with self.subTest(flag):
                result = self.run_launcher(*arguments)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn(f"--{flag}", result.stderr)
                self.assert_no_launch()

    def env_with_flags(self, *flags):
        return {**self.env, "MOCK_KWIN_HELP": "\n".join([self.env["MOCK_KWIN_HELP"], *(f"  --{flag}" for flag in flags)])}

    def test_starts_xwayland_only_when_supported(self):
        result = self.run_launcher("--xwayland")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("--xwayland", result.stderr)
        self.assert_no_launch()
        # Similar flags must not count as support for the plain one.
        similar = self.env["MOCK_KWIN_HELP"] + "\n  --xwayland-fd <fd>  Socket"
        self.assertNotEqual(self.run_launcher("--xwayland", env={**self.env, "MOCK_KWIN_HELP": similar}).returncode, 0)
        help_text = similar + "\n  --xwayland  Start a rootless Xwayland"
        env = {**self.env, "DISPLAY": ":99", "MOCK_KWIN_HELP": help_text}
        self.assertEqual(self.run_launcher("--xwayland", env=env).returncode, 0)
        payload = json.loads(self.log.read_text())
        self.assertIn("--xwayland", payload["args"])
        self.assert_unset(payload["env"], "DISPLAY")


if __name__ == "__main__":
    unittest.main(verbosity=2)
