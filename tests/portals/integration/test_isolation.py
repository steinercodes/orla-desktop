#!/usr/bin/env python3
"""The private runtime directory that keeps test portals away from the host. Starts no portal and no compositor."""

import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "support"))

import private_runtime  # noqa: E402
from private_runtime import PrivateRuntime  # noqa: E402


class PrivateRuntimeTest(unittest.TestCase):
    def test_is_separate_from_the_host_and_closed_to_other_users(self):
        with PrivateRuntime() as runtime:
            self.assertNotEqual(runtime.path, Path(os.environ["XDG_RUNTIME_DIR"]))
            self.assertFalse(runtime.path.is_relative_to(os.environ["XDG_RUNTIME_DIR"]))
            self.assertEqual(runtime.path.stat().st_mode & 0o777, 0o700)

    def test_socket_paths_fit_in_an_address(self):
        with PrivateRuntime() as runtime:
            self.assertLess(len(str(runtime.path / "pipewire-0-manager.lock")), 108)

    def test_environment_replaces_every_way_back_to_the_host(self):
        with PrivateRuntime() as runtime:
            environment = runtime.environment({
                "XDG_RUNTIME_DIR": "/run/user/1000", "PIPEWIRE_REMOTE": "/run/user/1000/pipewire-0",
                "PULSE_SERVER": "unix:/run/user/1000/pulse/native", "DISPLAY": ":0",
                "WAYLAND_DISPLAY": "orla-dev-1", "KEEP": "yes"})
            self.assertEqual(environment["XDG_RUNTIME_DIR"], str(runtime.path))
            self.assertEqual(environment["PIPEWIRE_RUNTIME_DIR"], str(runtime.path))
            self.assertEqual(environment["WAYLAND_DISPLAY"], "/run/user/1000/orla-dev-1")
            self.assertEqual(environment["KEEP"], "yes")
            for name in ("PIPEWIRE_REMOTE", "PULSE_SERVER", "DISPLAY"):
                self.assertNotIn(name, environment)

    def test_refuses_a_socket_that_is_not_nested(self):
        with PrivateRuntime() as runtime:
            for name in ("wayland-0", "/run/user/1000/wayland-0"):
                with self.assertRaisesRegex(AssertionError, "nested"):
                    runtime.environment({"XDG_RUNTIME_DIR": "/run/user/1000", "WAYLAND_DISPLAY": name})

    def test_removes_everything_when_nothing_is_mounted(self):
        runtime = PrivateRuntime()
        (runtime.path / "doc").mkdir()
        (runtime.path / "doc" / "leftover").write_text("x")
        runtime.close()
        self.assertFalse(runtime.path.exists())
        runtime.close()

    def test_never_deletes_through_a_mount(self):
        """Files seen through the document portal are the user's real files."""
        with tempfile.TemporaryDirectory() as folder:
            real_file = Path(folder) / "real"
            real_file.write_text("keep")
            runtime = PrivateRuntime()
            (runtime.path / "doc").symlink_to(folder)
            with mock.patch.object(private_runtime, "mounts_below", return_value=[runtime.path / "doc"]), \
                    mock.patch.object(private_runtime, "UNMOUNT_TIMEOUT", 0), \
                    mock.patch.object(private_runtime, "unmount") as unmount:
                with self.assertRaisesRegex(RuntimeError, "still mounted"):
                    runtime.close()
                unmount.assert_called_with(runtime.path / "doc")
            self.assertTrue(runtime.path.exists())
            runtime.close()
            self.assertEqual(real_file.read_text(), "keep")

    def test_finds_mounts_only_below_the_directory(self):
        host_documents = Path(os.environ["XDG_RUNTIME_DIR"]) / "doc"
        mounted = subprocess.run(["mountpoint", "-q", str(host_documents)]).returncode == 0
        self.assertEqual(host_documents in private_runtime.mounts_below(host_documents.parent), mounted)
        with PrivateRuntime() as runtime:
            self.assertEqual(private_runtime.mounts_below(runtime.path), [])

    def test_unmounts_only_its_own_directory(self):
        with self.assertRaisesRegex(AssertionError, "private"):
            private_runtime.unmount(Path(os.environ["XDG_RUNTIME_DIR"]) / "doc")


if __name__ == "__main__":
    unittest.main()
