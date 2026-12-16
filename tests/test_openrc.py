#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Exercise the actual installer in a temporary tree with a fake OpenRC service."""
import importlib.util
from pathlib import Path
import tempfile
import unittest


SCRIPT = Path(__file__).resolve().parents[1] / "packaging/openrc/manage.py"


class Lifecycle(unittest.TestCase):
    def setUp(self):
        spec = importlib.util.spec_from_file_location("installer", SCRIPT)
        m = self.m = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(m)
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        for key in ("SRC", "STATE", "INIT", "HOOK", "READER", "LOADED", "LINK", "MODULES", "LABELS"):
            setattr(m, key, Path(tmp.name) / getattr(m, key).relative_to("/"))
        m.LINK.parent.mkdir(parents=True)
        self.starts = 0
        self.fail_at = -1
        self.version = b"old"
        self.builds = []
        self.releases = []
        m.LIVE = "7.0-test"
        m.check_board = lambda: None
        m.running = m.LOADED.exists
        m.build = self.build
        m.command = self.command
        m.output = self.output

    def build(self, ver, sources):
        self.builds.append(ver)
        self.assertIn(self.m.SRC / "firmware.h", sources)
        return self.version

    def output(self, *args):
        self.assertEqual(args[0], "modinfo")
        if args[1] == "-k":
            return str(self.m.module(args[2]))
        return args[-1].read_text()

    def command(self, *args):
        m = self.m
        if args[0] == "rc-service" and args[-1] == "stop":
            (m.LOADED / "srcversion").unlink()
            m.LOADED.rmdir()
        elif args[0] == "rc-service" and args[-1] == "start":
            self.starts += 1
            m.LOADED.mkdir(parents=True)
            (m.LOADED / "srcversion").write_bytes(m.module(m.LIVE).read_bytes())
        elif args[0] == "rc-update":
            if args[1] == "add":
                m.LINK.symlink_to(m.INIT)
            else:
                m.LINK.unlink()
        elif args[0] == m.READER:
            if self.starts == self.fail_at:
                raise RuntimeError("Simulated reader failure")
        elif args[0] == "depmod":
            self.releases.append(args[-1])
        else:
            self.assertEqual(args[0], "sensors")

    def change(self, action):
        self.m.change(action, self.m.LIVE)

    def test_lifecycle(self):
        m = self.m
        self.change("install")
        old = m.checked_files()
        self.version = b"new"
        self.change("update")
        self.assertEqual(m.module(m.LIVE).read_bytes(), self.version)
        self.change("rollback")
        self.assertEqual(old, m.checked_files())
        self.assertEqual((m.LOADED / "srcversion").read_bytes(), b"old")
        self.change("remove")
        self.assertFalse(any(p.exists() for p in old))
        self.assertFalse(m.LINK.is_symlink())
        self.assertFalse(m.running())

    def test_failed_upgrade(self):
        m = self.m
        self.change("install")
        old = m.checked_files()
        self.version = b"new"
        self.fail_at = 2
        with self.assertRaisesRegex(RuntimeError, "reader failure"):
            self.change("update")
        self.assertEqual(old, m.checked_files())
        self.assertTrue(m.running())
        self.assertEqual((m.LOADED / "srcversion").read_bytes(), b"old")

    def test_failed_install(self):
        self.fail_at = 1
        with self.assertRaisesRegex(RuntimeError, "reader failure"):
            self.change("install")
        self.assertFalse(self.m.running())
        self.assertFalse(self.m.INIT.exists())
        self.assertFalse(self.m.LINK.is_symlink())

    def test_rebuild_targets_and_preserves_service(self):
        m = self.m
        self.change("install")
        m.change("rebuild", "7.1-test")
        self.assertEqual(self.releases[-1], "7.1-test")
        self.assertEqual(self.starts, 1)
        self.assertTrue(m.module("7.1-test").exists())
        m.module("7.1-test").unlink()
        m.change("rebuild", "7.1-test")
        self.assertTrue(m.module("7.1-test").exists())
        self.change("remove")
        self.assertFalse(m.module("7.1-test").exists())

    def test_local_changes(self):
        m = self.m
        self.change("install")
        m.LABELS.write_text("custom")
        for action in ("remove", "update"):
            with self.assertRaisesRegex(RuntimeError, "changed"):
                self.change(action)
        self.assertEqual(m.LABELS.read_text(), "custom")
        self.assertEqual(self.starts, 1)

    def test_collisions(self):
        m = self.m
        m.READER.parent.mkdir(parents=True)
        m.READER.symlink_to("missing")
        with self.assertRaisesRegex(RuntimeError, "Symlink"):
            self.change("install")
        m.READER.unlink()
        m.READER.write_text("other")
        with self.assertRaisesRegex(RuntimeError, "unmanaged"):
            self.change("install")
        self.assertEqual(m.READER.read_text(), "other")

    def test_kernel_name(self):
        for name in ("", "7/../test", "../../", "/tmp", "7..1", "7 x"):
            with self.assertRaises(RuntimeError):
                self.m.release(name)


if __name__ == "__main__":
    unittest.main()
