"""No real USB ports, Mac settings or players are accessed by these tests."""
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest import TestCase
from unittest.mock import MagicMock, patch
import json

import dial
from companion import media


def port(name="A", serial="fixture", vid=0x303A, pid=0x1001):
    return SimpleNamespace(device="/dev/cu.usbmodem" + name, serial_number=serial, vid=vid, pid=pid)


class TestDial(TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)
        for obj, attr, value in [(dial, "PAIRING", self.folder / "serial"), (media, "LIBRARY", self.folder),
                                 (dial, "comports", MagicMock(return_value=[port()])),
                                 (dial.serial, "Serial", MagicMock())]:
            guard = patch.object(obj, attr, value)
            guard.start()
            self.addCleanup(guard.stop)

    def test_select_only_unique_native_device(self):
        a, b = port(), port("B", "other")
        dial.comports.return_value = [a, b, port(pid=0), port(serial=""), port(vid=0), port(serial=None)]
        self.assertEqual(dial.candidates(), [a,b])
        self.assertIsNone(dial.select([a,b]))
        self.assertEqual(dial.select([a,b], b.device), b)
        self.assertIsNone(dial.select([b], identity=a.serial_number))
        moved = port("C")
        self.assertEqual(dial.select([b,moved], identity=a.serial_number), moved)
        self.assertIsNone(dial.select([a,moved], a.device))

    def test_pairing_requires_heartbeat_and_never_writes_to_dial(self):
        link = dial.serial.Serial.return_value
        link.__enter__.return_value = link
        link.read.side_effect = [b"unrelated\nWAVE1 MEDIA 00000000 1\nWAVE1 ME", b"DIA 00000001 0\n"]
        with patch("builtins.print"):
            dial.pair(None)
        self.assertEqual(link.read.call_count, 2)
        self.assertFalse(link.dtr or link.rts)
        link.write.assert_not_called()
        self.assertEqual(dial.PAIRING.read_text(), "fixture")
        self.assertEqual(dial.PAIRING.stat().st_mode & 0o077, 0)

    def test_port_swap_and_missing_heartbeat_leave_existing_selection_alone(self):
        dial.PAIRING.write_text("previous")
        dial.comports.side_effect = [[port()], [port(serial="different")]]
        with self.assertRaises(OSError):
            dial.pair(None)
        dial.serial.Serial.return_value.close.assert_called_once()
        dial.comports.side_effect = None
        with patch.object(dial, "identify", return_value=False), self.assertRaises(SystemExit):
            dial.pair(None)
        self.assertEqual(dial.PAIRING.read_text(), "previous")

    def test_no_media_before_handshake_or_after_expiration(self):
        pool, link = MagicMock(), MagicMock()
        b = media.MediaBridge(pool)
        self.assertFalse(b.step(link, b"ESP boot\nWAVE1 MEDIA 00000000 1\n"))
        b.receive(b"WAVE1 MEDIA 00000021 1\n", 1)
        b.receive(b"WAVE1 CMD 00000021 %08x 1 0 level 80\n" % b.host, 2)
        self.assertTrue(b.changes)
        b.pending = b"old data"
        with patch.object(media.time, "monotonic", return_value=5):
            self.assertFalse(b.step(link, b""))
        self.assertFalse(b.changes or b.pending or b.session)
        link.write.assert_not_called()
        pool.submit.assert_not_called()

    def test_unicode_packet_fits_the_dial(self):
        b = media.MediaBridge(None)
        b.receive(b"WAVE1 MEDIA 12345678 1\n", 0)
        b.tracks = [["Ж" * 60, "ა" * 60, True, 0] for _ in range(2)]
        b.lists = [[i + 1, "Ж" * 42, 0] for i in range(6)]
        body = b.packet().split(b" ",3)[-1]
        self.assertLessEqual(len(body), 3000)
        data = json.loads(body)["mac"]
        self.assertEqual(data["tracks"][0][:2], ["Ж" * 31, "ა" * 21])
        self.assertEqual(data["lists"][0][1], "Ж" * 23)

    def test_safari_script_is_opt_in(self):
        data = dict(bundleIdentifier="com.apple.Safari", title="Video", duration=200, elapsedTimeNow=50)
        key = media.safari_seek(data)[0]
        with patch.object(media, "run", return_value=json.dumps(data)), patch.object(media.time, "sleep"), \
             patch.object(media.safari_video, "move") as script, self.assertLogs(media.LOG, level="WARNING"):
            media.jump_in_safari(key, 15)
            script.assert_not_called()
