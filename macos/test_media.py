from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import Future, ThreadPoolExecutor
from unittest.mock import patch
import unittest
import json
import zlib
from companion import media
import io
from functools import lru_cache
from PIL import Image


@lru_cache(maxsize=3)
def fixture_png(index):
    output = io.BytesIO()
    Image.new("RGB", (64, 80), (32, index * 85, 160)).save(output, format="PNG")
    return output.getvalue()


def example():
    bridge = media.MediaBridge(None)
    bridge.receive(b"WAVE1 MEDIA 00000011 1\n", 1)
    bridge.host = 0xabcdef12
    bridge.level = 56
    bridge.tracks = [["Example Song", "Artist A | Spotify", True, 0],
                     ["Second Song", "Artist B", False, 0]]
    bridge.lists = [[i+100, title, 0] for i, title in enumerate(
        ("Favorites", "Sunday Morning", "Deep Focus", "Home", "Jazz", "Driving"))]
    bridge.loaded = True
    for i in range(media.NEXT_SLOT+1):
        bridge.store(i, media.cover_bytes(fixture_png(i % 3)))
    return bridge


class TestMedia(unittest.TestCase):
    def setUp(self):
        folder = TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        library = patch.object(media, "LIBRARY", Path(folder.name))
        library.start()
        self.addCleanup(library.stop)
        # Tests must never invoke local players or read the real output.
        for guard in (patch.object(media.subprocess, "run", side_effect=AssertionError("unmocked process")),
                      patch.object(media.output_volume, "core_audio", side_effect=AssertionError("unmocked output"))):
            guard.start()
            self.addCleanup(guard.stop)

    def test_favorite(self):
        b=example()
        for n, desired in enumerate((False, True)):
            pid="0123456789ABCDEF"
            b.accept("music",(("A","B",True),"",pid,desired))
            m=json.loads(b.packet().split(b" ",3)[-1])["mac"]
            self.assertEqual(m["starred"],desired)
            op="unstar" if desired else "star"
            for target,key in ((0,m["fav"]),(1,m["fav"]+1),(1,m["fav"])):
                b.receive(f"WAVE1 CMD 00000011 {b.host:08x} {n+1} {target} {op} {key}\n".encode(),1.1)
            self.assertEqual(len(b.changes),1)
            self.assertEqual(b.changes.pop()[5],pid)
            with patch.object(media,"run",return_value=str(not desired).lower()) as run:
                confirmation=media.transport(op,1,pid)
                run.assert_called_once_with("osascript",media.MUSIC,op,pid)
            b.accept("transport",confirmation)
            self.assertEqual(json.loads(b.packet().split(b" ",3)[-1])["mac"]["starred"],not desired)
            b.accept("transport",("FEDCBA9876543210",desired))
            self.assertEqual(b.favorite,not desired)
        b.accept("music",(("B","B",True),"","",None))
        self.assertFalse(b.favorite_key)

    def test_favorite_ignores_poll_started_before_confirmation(self):
        b = example()
        pid = "0123456789ABCDEF"
        before = (("Song", "Artist", True), "", pid, False)
        b.accept("music", before)
        poll = b.jobs["music"] = Future()
        write = b.jobs["transport"] = Future()
        write.set_result((pid, True))
        with patch.object(b, "task"):
            b.poll(1.1)
            self.assertTrue(json.loads(b.pending.split(b" ", 3)[-1])["mac"]["starred"])
            poll.set_result(before)
            b.poll(1.2)
            self.assertTrue(b.favorite)
            # A later change from the Music app is still authoritative.
            b.accept("music", before)
            self.assertFalse(b.favorite)

    def test_upcoming_match_skip_and_stale(self):
        for hit in (True, False):
            b = media.MediaBridge(None)
            b.accept("music", (("First","Artist",True),"","1"*16))
            b.predicting = (b.music_id, b.playlist)
            with patch.object(media, "read_cover",return_value=("2"*16+"\tSecond\tArtist",b"image")):
                result=media.upcoming("1"*16)
            b.accept("upcoming",result)
            self.assertEqual(b.images[8][1],b"image")
            self.assertFalse(b.tracks[1][3])
            b.accept("music", (("Second" if hit else "Different","Artist",True),"","2"*16))
            self.assertEqual(b.images[1][1],b"image" if hit else b"")
            b.accept("upcoming",result)
            self.assertFalse(b.images[8][0])
            b.reset()
            self.assertFalse(b.images)

    def test_catalog_reorders_without_blank_images(self):
        with TemporaryDirectory() as path:
            b=media.MediaBridge(None,media.Library(Path(path)))
            rows="0000000000000001\tOne\ttrue\n0000000000000002\tTwo\tfalse"
            b.accept("catalog",rows)
            b.store(2,b"cover1")
            b.store(3,b"cover2")
            b.library.observed("0000000000000002","A")
            b.accept("catalog",rows)
            self.assertEqual(b.images[2][1],b"cover2")
            self.assertEqual(b.images[3][1],b"cover1")
            b.loading=b.cover_queue[0]
            b.accept("cover",b"")
            self.assertEqual(b.images[2][1],b"cover2")

    def test_follow_active_player_and_cover_ack(self):
        b = media.MediaBridge(None)
        b.receive(b"WAVE1 MEDIA 00000011 0\n", 1)
        b.accept("music", (("Song","Artist",True),"","0"*16))
        b.accept("now", (("Song","Artist",True), b"cover", False, ("com.apple.Music","Song","Artist"), 0))
        self.assertEqual(json.loads(b.packet().split(b" ",3)[-1])["mac"]["active"],1)
        self.assertTrue(json.loads(b.packet().split(b" ",3)[-1])["mac"]["nowIsMusic"])
        done = b"WAVE1 ACK ART 00000011 %08x %08x 1 1\n"
        with self.assertLogs("universal_dial.media",level="INFO") as logs:
            b.receive(done%(b.host,1),1.1)
            b.receive(done%(b.host,b.images[1][0]),1.2)
            self.assertEqual(len(logs.output),1)
        b.accept("now", (("Video","Safari",True), b"", True, ("com.apple.Safari","Video",""), 0))
        self.assertEqual(b.active_player(),1)
        b.accept("music", (("Song","Artist",False),"","0"*16))
        self.assertEqual(b.active_player(),0)
        b.accept("now", (("Video","Safari",False), b"", True, ("com.apple.Safari","Video",""), 0))
        self.assertEqual(b.active_player(),-1)

    def test_duplicate_source_requires_music_owner_and_available_music(self):
        b = media.MediaBridge(None)
        paused = ("Song", "Artist", False)
        b.accept("now", (paused, b"", False, ("com.apple.Music", "Song", "Artist"), 0))
        self.assertFalse(b.now_is_music())
        b.accept("music", (paused, "", "0"*16))
        self.assertTrue(b.now_is_music())
        b.accept("now", (paused, b"", True, ("com.apple.Safari", "Song", "Artist"), 0))
        self.assertFalse(b.now_is_music())

    def test_station(self):
        with TemporaryDirectory() as path:
            url = "https://music.apple.com/es/station/sample/ra.u-" + "a"*32 + "?l=en-GB"
            config = Path(path) / "station.json"
            image = media.base64.b64encode(fixture_png(0)).decode()
            config.write_text(json.dumps(dict(name="My Station", url=url, image=image)))
            b = media.MediaBridge(None, media.Library(Path(path)))
            b.receive(b"WAVE1 MEDIA 00000011 3\n", 1)
            b.accept("catalog", "\n".join(f"{i:016x}\tList {i}\ttrue" for i in range(1,8)))
            self.assertEqual(len(b.lists), 6)
            key, name, cover = b.lists[0]
            self.assertEqual(name, "My Station")
            self.assertTrue(cover)
            self.assertNotIn(url.encode(), b.packet())
            self.assertEqual(b.cover_queue[0][0], 3)
            b.receive(b"WAVE1 CMD 00000011 %08x 1 1 list %d\n" % (b.host,key), 1.1)
            with patch.object(media,"run") as run:
                media.transport("list",1,b.changes[0][5])
                run.assert_called_once_with("/usr/bin/open","-g","-b","com.apple.Music",
                                            url.replace("https:", "music:")+"&play=1")
                bad = url.replace("music.apple.com","music.apple.com.example.org")
                media.transport("list",1,bad)
                self.assertEqual(run.call_count,1)
                config.write_text(json.dumps(dict(name="Bad",url=bad)))
                self.assertFalse(media.Library(Path(path)).station)
            b.accept("catalog","")
            self.assertEqual(len(b.lists),1)

    def test_missing_art_retry_and_stale_completion(self):
        with ThreadPoolExecutor(max_workers=5) as pool, patch.object(media,"music_image",side_effect=[b"",b"cover"]) as get:
            b = media.MediaBridge(pool)
            b.receive(b"WAVE1 MEDIA 00000011 2\n", 1)
            b.due.update(music=100,audio=100,now=100,catalog=100)
            b.accept("music", (("First","Artist",True),"","0"*16))
            b.poll(1)
            b.jobs["track_art"].result()
            b.poll(1.5)
            self.assertEqual(get.call_count,1)
            b.poll(2)
            b.jobs["track_art"].result()
            b.poll(2.1)
            self.assertEqual(b.images[1][1],b"cover")
            b.accept("music", (("Second","Artist",True),"","0"*16))
            b.accept("track_art",b"late")
            self.assertEqual(b.tracks[1][3],0)

    def test_matching_music_sources_only(self):
        b = media.MediaBridge(None)
        b.accept("music", (("Song","Artist",True),"","0"*16))
        def update(bundle, image, title="Song"):
            b.accept("now", ((title,"Artist",True), image, False, (bundle,title,"Artist"), 0))
        update("com.apple.Safari", b"browser")
        self.assertFalse(b.tracks[1][3])
        update("com.apple.Music", b"other", "Another")
        self.assertFalse(b.tracks[1][3])
        update("com.apple.Music", b"song")
        update("com.apple.Music", b"")
        self.assertEqual(b.images[1][1],b"song")
        self.assertEqual(b.images[0][1],b"song")
        update("com.apple.Safari", b"")
        self.assertFalse(b.tracks[0][3])
        update("com.apple.Music", b"")
        self.assertEqual(b.images[0][1],b"song")

    def test_stream_with_no_library_id(self):
        image = media.base64.b64encode(fixture_png(0)).decode()
        with patch.object(media, "run", return_value=json.dumps([dict(title="Song",artist="Artist",artworkData=image)])) as run:
            self.assertEqual(len(media.music_image(("", "Song","Artist"))),41472)
            run.assert_called_once_with(media.CONTROL,"get","--bundle-id=com.apple.Music",timeout=10)
            self.assertFalse(media.music_image(("", "Wrong","Artist")))

    def test_frames(self):
        b = example()
        packets = [b.packet()]
        for k in range(media.NEXT_SLOT+1):
            key, image = b.images[k]
            self.assertEqual(len(image), 144*144*2)
            for band in range(6):
                req = f"WAVE1 ART 00000011 abcdef12 {key:08x} {k} {band}\n".encode()
                b.receive(req[:12], 2)
                b.receive(req[12:], 2)
                packets.append(b.art_packet())
        for frame in packets:
            _, session, crc, data = frame.strip().split(b" ", 3)
            self.assertEqual(int(session,16),17)
            self.assertEqual(int(crc,16),zlib.crc32(data))
            self.assertLessEqual(len(data),16384)


    def test_two_laptops(self):
        a, b = media.MediaBridge(None), media.MediaBridge(None)
        for peer in (a,b):
            peer.receive(b"WAVE1 MEDIA 00000021 1\n", 4)
        self.assertNotEqual(a.host, b.host)
        def cmd(peer, seq=1, op="mute 1"):
            return f"WAVE1 CMD 00000021 {peer.host:08x} {seq} 0 {op}\n".encode()
        for peer in (a,b):
            peer.receive(cmd(a)*2, 4.1)
        self.assertEqual(len(a.changes), 1)
        self.assertFalse(b.changes)
        b.receive(cmd(b, 1,"level 101")+cmd(b, 2, "mute 2")+cmd(b, 3,"list 4"), 4.3)
        self.assertFalse(b.changes)
        b.receive(cmd(b,4,"level 33")+cmd(b,5,"level 36"), 4.5)
        self.assertEqual([c[2] for c in b.changes], [36])
        b.receive(b"WAVE1 OFFICE 12345678\n", 5)
        self.assertFalse(b.changes)
        a.receive(cmd(a,6), 8)
        self.assertIsNone(a.session)
        self.assertFalse(a.changes)

    def test_ranking(self):
        with TemporaryDirectory() as path:
            lib = media.Library(Path(path))
            catalog = "0000000000000001\tOne\ttrue\n0000000000000002\tTwo\tfalse"
            self.assertEqual(lib.choose(catalog)[0][1], "One")
            lib.observed("0000000000000002", "A")
            lib.observed("0000000000000002", "A")
            self.assertEqual(lib.counts["0000000000000002"],1)
            self.assertEqual(media.Library(Path(path)).choose(catalog)[0][1], "Two")

    def test_distinct_destinations(self):
        with patch.object(media, "run", return_value="") as run:
            media.transport("toggle",0)
            run.assert_called_with(media.CONTROL,"toggle-play-pause")
            media.transport("toggle",1)
            run.assert_called_with("osascript",media.MUSIC,"toggle")
            media.transport("list",1,"000000000000001A")
            run.assert_called_with("osascript",media.MUSIC,"list","000000000000001A")
            media.transport("list",1,"not a playlist")
            self.assertEqual(run.call_count,3)

    def test_safari(self):
        for state, command in [(True, "pause"), (False, "play")]:
            session = {"bundleIdentifier":"com.apple.WebKit.GPU",
                       "parentApplicationBundleIdentifier":"com.apple.Safari",
                       "title":"Video","playing":state}
            with patch.object(media,"run",return_value=json.dumps(session)) as run:
                b=media.MediaBridge(None)
                b.receive(b"WAVE1 MEDIA 00000011 1\n", 1)
                b.accept("now",media.system_track())
                self.assertTrue(json.loads(b.packet().split(b" ",3)[-1])["mac"]["safari"])
                b.receive(b"WAVE1 CMD 00000011 %08x 1 0 toggle 0\n"%b.host,1.1)
                self.assertTrue(b.changes[0][-1])
                media.transport("toggle",0,safari=b.safari)
                run.assert_called_with(media.CONTROL,command)
                run.reset_mock()
                media.transport("previous",0,safari=True)
                media.transport("next",0,safari=True)
                run.assert_not_called()
                media.transport("next",1,safari=True)
                run.assert_called_with("osascript",media.MUSIC,"next")

    @patch.object(media.time, "sleep", return_value=None)
    def test_safari_seek_buttons(self, _):
        data = dict(parentApplicationBundleIdentifier="com.apple.Safari", title="Video",
                    contentItemIdentifier="A", duration=90, elapsedTimeNow=20.25,
                    supportedCommands=[dict(id=24, enabled=True)])
        b = media.MediaBridge(None)
        b.receive(b"WAVE1 MEDIA 00000011 1\n", 1)
        with patch.object(media, "run", return_value=json.dumps(data)):
            b.accept("now", media.system_track())
        key = json.loads(b.packet().split(b" ",3)[-1])["mac"]["seek15"]
        self.assertTrue(key)
        for seq, source, arg in [(1, 1, key), (2, 0, key+1), (3, 0, key)]:
            b.receive(b"WAVE1 CMD 00000011 %08x %d %d back15 %d\n" % (b.host,seq,source,arg),1.1)
        b.receive(b"WAVE1 CMD 00000011 %08x 4 0 forward15 %d\n" % (b.host,key),1.2)
        self.assertEqual([c[0] for c in b.changes], ["back15", "forward15"])
        for op, pos, result in [("back15",20.25,5.25), ("forward15",20.25,35.25),
                                ("back15",4,0), ("forward15",87,90)]:
            live = dict(data, elapsedTimeNow=pos, playing=False)
            responses = [json.dumps(live), "", json.dumps(dict(live,elapsedTimeNow=result))]
            with patch.object(media, "run", side_effect=responses) as run:
                media.transport(op,0,safari=True,token=key)
                run.assert_any_call(media.CONTROL,"seek",str(result))
                self.assertEqual(run.call_count,3)
        for change in [dict(contentItemIdentifier="B"), dict(parentApplicationBundleIdentifier="com.apple.Music"),
                       dict(isLiveStream=True), dict(duration=0), dict(elapsedTimeNow=None)]:
            with patch.object(media, "run", return_value=json.dumps(dict(data, **change))) as run:
                media.transport("forward15",0,safari=True,token=key)
                run.assert_called_once_with(media.CONTROL,"get","--now","--no-artwork")

    def test_safari_play_pause_only(self):
        data = dict(bundleIdentifier="com.apple.WebKit.GPU", parentApplicationBundleIdentifier="com.apple.Safari",
                    title="Video", duration=360.25, elapsedTimeNow=55.2, playbackRate=1)
        b = media.MediaBridge(None)
        b.receive(b"WAVE1 MEDIA 00000011 1\n", 1)
        key = media.safari_seek(data)[0]
        self.assertTrue(key)
        for commands in ([dict(id=i, enabled=True) for i in (0,1)], [], None):
            with patch.object(media, "run", return_value=json.dumps(dict(data, supportedCommands=commands))):
                b.accept("now", media.system_track())
            packet = json.loads(b.packet().split(b" ",3)[-1])["mac"]
            self.assertTrue(packet["safari"])
            self.assertEqual(packet["seek15"], key)
        for change in [dict(duration=float("inf")), dict(isLiveStream=True), dict(elapsedTimeNow=-1)]:
            self.assertEqual(media.safari_seek(dict(data, **change)), (0, None))

    @patch.object(media.time, "sleep", return_value=None)
    @patch.object(media, "SAFARI_VIDEO", True)
    def test_youtube_direct_and_ignored_system_seek(self, _):
        data = dict(bundleIdentifier="com.apple.WebKit.GPU", parentApplicationBundleIdentifier="com.apple.Safari",
                    title="Video", duration=360.25, elapsedTimeNow=47.5, playbackRate=1)
        key = media.safari_seek(data)[0]
        for op, target in (("back15",32.5), ("forward15",62.5)):
            for absolute in (True, False):
                live = json.dumps(dict(data,supportedCommands=[dict(id=24,enabled=absolute)]))
                reads = [live] + (["",live] if absolute else []) + ["sent",json.dumps(dict(data,elapsedTimeNow=target))]
                with patch.object(media, "run", side_effect=reads) as run:
                    media.transport(op,0,safari=True,token=key)
                    scripts = [c.args for c in run.call_args_list if c.args[0]=="osascript"]
                    self.assertEqual(len(scripts),1)
                    self.assertIn(str(target),scripts[0][-1])
                    self.assertEqual(run.call_count,len(reads))
        for result in ("ambiguous","unseekable","unmatched",media.subprocess.TimeoutExpired("osascript",3)):
            reads = [json.dumps(data),result,json.dumps(dict(data,title="Other"))]
            with patch.object(media, "run", side_effect=reads) as run:
                media.transport("forward15",0,safari=True,token=key)
                self.assertFalse(any(c.args[1]=="seek" for c in run.call_args_list))

    def test_safari_relative_only(self):
        options = {"kMRMediaRemoteOptionSkipInterval":[15]}
        data = dict(bundleIdentifier="com.apple.Safari", title="Video",
                    supportedCommands=[dict(id=c, enabled=True, options=options) for c in (17,18)])
        key, timeline = media.safari_seek(data)
        self.assertTrue(key)
        self.assertIsNone(timeline)
        with patch.object(media,"run",return_value=json.dumps(data)) as run:
            media.transport("back15",0,safari=True,token=key)
            run.assert_called_with(media.CONTROL,"send","18")
            media.transport("forward15",0,safari=True,token=key)
            run.assert_called_with(media.CONTROL,"send","17")
        options["kMRMediaRemoteOptionSkipInterval"] = [30]
        self.assertFalse(media.safari_seek(data)[0])

    @patch.object(media.time, "sleep", return_value=None)
    def test_safari_native_jump_and_bounded_fallback(self, _):
        commands = [dict(id=i, enabled=True, options={"kMRMediaRemoteOptionSkipInterval":[15]})
                    for i in (17, 18, 24)]
        data = dict(bundleIdentifier="com.apple.WebKit.GPU", parentApplicationBundleIdentifier="com.apple.Safari",
                    title="Video", duration=200, elapsedTimeNow=50, playing=True,
                    supportedCommands=commands)
        key = media.safari_seek(data)[0]
        for op, code, dest in (("forward15","17",65), ("back15","18",35)):
            for update, retry in [
                (dict(elapsedTimeNow=dest+.35), False),
                (dict(elapsedTimeNow=50.35), True),
                (dict(elapsedTimeNow=95), False),
                (dict(playing=False), False),
                (dict(title="Next tab"), False),
                (dict(parentApplicationBundleIdentifier="com.apple.Music"), False),
                (dict(supportedCommands=[]), True),
                (dict(supportedCommands=[],duration=None), False),
            ]:
                with self.subTest(op=op,update=update):
                    reads = [json.dumps(data), "", json.dumps(dict(data, **update)), "",
                             json.dumps(dict(data, elapsedTimeNow=dest))]
                    with patch.object(media, "run", side_effect=reads) as run:
                        media.transport(op,0,safari=True,token=key)
                        calls = [c.args[1:] for c in run.call_args_list if c.args[1] != "get"]
                        self.assertEqual(calls, [("send",code)] + ([("seek",str(dest))] if retry else []))

    def test_safari_changed_player(self):
        self.assertTrue(media.is_safari({"bundleIdentifier":"com.apple.Safari"}))
        with patch.object(media,"run",return_value='{"bundleIdentifier":"com.apple.Music"}') as run:
            media.transport("toggle",0,safari=True)
            run.assert_called_once_with(media.CONTROL,"get","--no-artwork")

    def test_direct_volume(self):
        output = media.output_volume
        with patch.object(output, "read", side_effect=[11, 0, .55, 12, 0, 13, 1]), \
             patch.object(output, "writable", return_value=True), \
             patch.object(output, "write") as write, patch.object(media, "run") as legacy:
            self.assertEqual(media.audio(), (55, False))
            write.assert_not_called()
            self.assertEqual(media.audio("level", 60), (60, False))
            device, prop, value = write.call_args.args
            self.assertEqual(device, 12)
            self.assertIs(prop, output.VOLUME)
            self.assertAlmostEqual(value.value, .60)
            self.assertEqual(media.audio("level", 35), (35, False))
            self.assertEqual(write.call_count, 3)
            self.assertEqual(write.call_args.args[:2], (13, output.MUTE))
            self.assertEqual(write.call_args.args[2].value, 0)
            legacy.assert_not_called()

    def test_volume_limits(self):
        output = media.output_volume
        with patch.object(output, "read", side_effect=[11, 1]), \
             patch.object(output, "writable", return_value=True), \
             patch.object(output, "write") as write:
            for level in (-1, 101):
                with self.assertRaises(ValueError):
                    media.audio("level", level)
            write.assert_not_called()
            self.assertEqual(media.audio("level", 0), (0, True))
            self.assertEqual(write.call_count, 1)
            self.assertIs(write.call_args.args[1], output.VOLUME)
            self.assertEqual(write.call_args.args[2].value, 0)

    @patch.object(media.output_volume, "volume", side_effect=OSError)
    def test_mute_and_volume(self, unavailable):
        with patch.object(media, "run", return_value="36\ttrue") as run:
            self.assertEqual(media.audio("mute",1),(36,True))
            run.assert_called_with("osascript",media.SOUND,"mute","1")
            run.return_value="38\tfalse"
            self.assertEqual(media.audio("level",38),(38,False))
            unavailable.assert_called_once_with(38)
            run.assert_called_with("osascript",media.SOUND,"level","38")

    def test_serial(self):
        class Port:
            outgoing = b""
            data = b"WAVE1 MEDIA 00000012 1\n"
            def read(self, size):
                r, self.data = self.data, b""
                return r
            def write(self, data):
                self.outgoing += data
                return len(data)
        with patch.object(media,"audio",return_value=(34,False)), patch.object(media,"music_track",return_value=(("","",False),"","")), patch.object(media,"system_track",return_value=(("Song","Artist",True),b"",False,("app","Song","Artist"),0)),ThreadPoolExecutor(max_workers=4) as pool:
            m=media.MediaBridge(pool)
            port = Port()
            m.step(port, port.read(8192))
            for job in list(m.jobs.values()):
                job.result()
            for _ in range(3):
                m.step(port, port.read(8192))
            self.assertIn(b"Song",port.outgoing)
            self.assertIn(b'"level":34', port.outgoing)
            self.assertEqual(m.session, 0x12)

if __name__=="__main__":
    unittest.main()
