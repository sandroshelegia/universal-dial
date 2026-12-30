"""Check login installation without modifying a real login service or opening USB."""
import plistlib
import subprocess
import tempfile
from pathlib import Path
import unittest
from unittest.mock import patch, Mock

import install


class InstallTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="dial test ")
        self.addCleanup(temp.cleanup)
        self.home = Path(temp.name)
        library = self.home / "Library"
        self.data = library / "Application Support/Universal Dial"
        self.plist = library / "LaunchAgents" / (install.LABEL + ".plist")
        self.data.mkdir(parents=True)
        self.pair = self.data / "usb-serial"
        self.pair.write_text("example")
        self.active = False

        def fake_prepare(folder):
            return [str(folder / "bin/python"), str(folder / "dial.py")]

        for attr, func in (("prepare", fake_prepare),
                           ("status", lambda: Mock(returncode=int(not self.active))),
                           ("start", lambda p: setattr(self, "active", True)),
                           ("stop", lambda: setattr(self, "active", False)),
                           ("run", lambda *args: None)):
            stub = patch.object(install, attr, side_effect=func)
            setattr(self, attr + "_mock", stub.start())
            self.addCleanup(stub.stop)
        tool = patch.object(install.shutil, "which", return_value="/example/bin/media-control")
        tool.start()
        self.addCleanup(tool.stop)

    def test_first_pair_update_and_removal(self):
        self.pair.unlink()
        install.manage(self.home)
        self.assertEqual(self.run_mock.call_args.args[-1], "--pair")
        cfg = plistlib.loads(self.plist.read_bytes())
        self.assertTrue(cfg["RunAtLoad"] and cfg["KeepAlive"] and self.active)
        self.assertIn("/example/bin", cfg["EnvironmentVariables"]["PATH"])
        old = Path(cfg["ProgramArguments"][1]).parent
        self.assertTrue(old.is_dir())
        self.pair.write_text("example")
        install.manage(self.home)
        self.assertEqual(self.run_mock.call_count, 1)
        self.assertFalse(old.exists())
        self.assertEqual(len(list(self.data.glob("helper-*"))), 1)
        install.manage(self.home, remove=True)
        self.assertFalse(self.active or self.plist.exists())
        self.assertEqual(self.pair.read_text(), "example")
        self.assertFalse(list(self.data.glob("helper-*")))

    def test_no_heartbeat_never_installs_agent(self):
        self.pair.unlink()
        self.run_mock.side_effect = subprocess.CalledProcessError(1, "pair")
        with self.assertRaises(subprocess.CalledProcessError):
            install.manage(self.home)
        self.start_mock.assert_not_called()
        self.assertFalse(self.plist.exists() or list(self.data.glob("helper-*")))

    def test_failed_update_recovers_old_helper(self):
        install.manage(self.home)
        initial = self.plist.read_bytes()
        versions = list(self.data.glob("helper-*"))
        self.start_mock.side_effect = [RuntimeError("failed"), None]
        with self.assertRaisesRegex(RuntimeError, "failed"):
            install.manage(self.home)
        self.assertEqual(self.start_mock.call_count, 3)
        self.assertEqual(self.plist.read_bytes(), initial)
        self.assertEqual(list(self.data.glob("helper-*")), versions)
        self.assertEqual(self.pair.read_text(), "example")

    def test_foreign_login_job_untouched(self):
        self.plist.parent.mkdir()
        self.plist.write_bytes(plistlib.dumps(dict(Label=install.LABEL, ProgramArguments=["other"])))
        with self.assertRaises(RuntimeError):
            install.manage(self.home)
        self.stop_mock.assert_not_called()
        self.prepare_mock.assert_not_called()
        self.assertTrue(self.plist.is_file())
