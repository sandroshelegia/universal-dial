"""Universal Dial USB media controls. No network requests or global media-key simulation."""
import base64
import io
import json
import logging
import math
from pathlib import Path
import re
import secrets
import subprocess
import tempfile
import time
import unicodedata
import zlib
from PIL import Image, ImageOps
from . import output_volume, safari_video

HERE = Path(__file__).resolve().parent
LOG = logging.getLogger("universal_dial.media")
CONNECTED = re.compile(rb"(?:^|\s)WAVE1 ACK MEDIA ([0-9a-f]{8}) ([0-9a-f]{8})(?:\x1b\[0m)?\r?$")
MUSIC = HERE / "music.applescript"
SOUND = HERE / "sound.applescript"
CONTROL = "media-control"
SAFARI_VIDEO = False
LIBRARY = Path.home() / "Library/Application Support/Universal Dial"
PID = re.compile(r"[0-9a-fA-F]{16}")
STATION = re.compile(r"https://music\.apple\.com/[a-z]{2}/station/[a-z0-9-]+/ra\.u-[a-f0-9]{32}(?:\?l=[a-z]{2}-[A-Z]{2})?")
HELLO = re.compile(rb"(?:^|\s)WAVE1 MEDIA ([0-9a-f]{8}) ([0-3])(?:\x1b\[0m)?\r?$")
COMMAND = re.compile(rb"(?:^|\s)WAVE1 CMD ([0-9a-f]{8}) ([0-9a-f]{8}) (\d{1,10}) ([01]) (level|mute|star|unstar|toggle|next|previous|list|back15|forward15) (\d{1,10})(?:\x1b\[0m)?\r?$")
NEXT_SLOT = 8
ART = re.compile(rb"(?:^|\s)WAVE1 ART ([0-9a-f]{8}) ([0-9a-f]{8}) ([0-9a-f]{8}) ([0-8]) ([0-5])(?:\x1b\[0m)?\r?$")
ART_DONE = re.compile(rb"(?:^|\s)WAVE1 ACK ART ([0-9a-f]{8}) ([0-9a-f]{8}) ([0-9a-f]{8}) ([0-8]) ([01])\r?$")


def run(*args, timeout=3):
    return subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                          check=True, timeout=timeout).stdout.decode().rstrip("\r\n")


def label(name):
    parts = []
    for c in name or "":
        if "А" <= c <= "я" or c in "Ёё":
            parts.append(c)
        elif "ა" <= c <= "ჰ" or "Ა" <= c <= "Ჰ":
            parts.append(c.lower())
        else:
            parts.append(unicodedata.normalize("NFKD", c).encode("ascii", "ignore").decode())
    text = "".join(parts)
    return " ".join(text.replace("~", "-").replace("_", " ").split())[:60]


def wire(session, body):
    data = json.dumps(body, separators=(",", ":"), ensure_ascii=True, allow_nan=False).encode("ascii")
    if len(data) > 16384:
        raise ValueError("Oversize frame")
    return b"\n!W1 %08x %08x " % (session, zlib.crc32(data)) + data + b"\n"


def cover_bytes(raw):
    """Convert a centre crop to six 24-row bands in the panel's byte order."""
    if not raw or len(raw) > 12000000:
        return b""
    try:
        with Image.open(io.BytesIO(raw)) as src:
            if src.width * src.height > 20000000:
                return b""
            img = ImageOps.fit(src.convert("RGB"), (144, 144), method=Image.Resampling.LANCZOS)
            data = bytearray()
            for r, g, b in img.get_flattened_data() if hasattr(img, "get_flattened_data") else img.getdata():
                data.extend(((r & 248) | (g >> 5), ((g & 28) << 3) | (b >> 3)))
            return bytes(data)
    except (OSError, ValueError, Image.DecompressionBombError):
        return b""


def read_cover(op, pid):
    if not PID.fullmatch(pid):
        return "", b""
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp) / "cover"
        try:
            metadata = run("osascript", MUSIC, op, pid, path, timeout=6)
            if path.is_file() and path.stat().st_size <= 12000000:
                return metadata, cover_bytes(path.read_bytes())
        except (OSError, subprocess.SubprocessError):
            pass
    return "", b""


def artwork(op, pid):
    return read_cover(op, pid)[1]


def upcoming(pid):
    metadata, image = read_cover("upcoming", pid)
    parts = metadata.split("\t")
    if image and len(parts) == 3 and PID.fullmatch(parts[0]) and parts[1]:
        return (parts[0], label(parts[1]), label(parts[2]) or "Apple Music"), image
    return None, b""


class Library:
    """Rank by observed Music plays on this laptop, using favorites to break ties."""
    def __init__(self, folder=None):
        folder = LIBRARY if folder is None else folder
        self.file = folder / "plays.json"
        self.station, self.station_image = None, b""
        try:
            info = json.loads((folder / "station.json").read_text())
            if STATION.fullmatch(info["url"]):
                self.station = (info["url"], label(info["name"])[:42] or "Station", True)
                self.station_image = cover_bytes(base64.b64decode(info.get("image", "")))
        except (OSError, ValueError, KeyError, TypeError, AttributeError):
            pass
        self.last = None
        try:
            rows = json.loads(self.file.read_text())
            self.counts = {k: v for k, v in rows.items() if PID.fullmatch(k) and type(v) is int}
        except (OSError, ValueError, AttributeError):
            self.counts = {}

    def observed(self, playlist, track):
        if not PID.fullmatch(playlist) or self.last == (playlist, track):
            return
        self.last = (playlist, track)
        self.counts[playlist] = self.counts.get(playlist, 0) + 1
        try:
            self.file.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
            with tempfile.NamedTemporaryFile(mode="w", dir=self.file.parent, delete=False) as tmp:
                json.dump(self.counts, tmp)
            Path(tmp.name).replace(self.file)
        except OSError:
            pass

    def choose(self, catalog):
        rows = []
        for line in catalog.splitlines():
            parts = line.split("\t")
            if len(parts) == 3 and PID.fullmatch(parts[0]):
                pid, name, fav = parts
                rows.append((pid, label(name)[:42] or "Playlist", fav == "true"))
        rows.sort(key=lambda row: (-self.counts.get(row[0], 0), not row[2], row[1]))
        if self.station:
            rows.insert(0, self.station)
        return rows[:6]


def audio(op="read", value=0):
    if op in ("read", "level"):
        try:
            return output_volume.volume(value if op == "level" else None)
        except (OSError, AttributeError):
            # Some outputs expose only the system scripting control.
            pass
    level, mute = run("osascript", SOUND, op, str(value)).split("\t")
    return (int(level) if level.isdigit() and int(level) <= 100 else -1, mute == "true")


def is_safari(data):
    # WebKit frequently reports its GPU process as the player.
    return any(data.get(key) in ("com.apple.Safari", "com.apple.SafariTechnologyPreview")
               for key in ("parentApplicationBundleIdentifier", "bundleIdentifier"))


def native_safari_skips(data):
    enabled = {c["id"]: c for c in data.get("supportedCommands") or []
               if isinstance(c, dict) and "id" in c and c.get("enabled")}
    return all((enabled.get(code, {}).get("options") or {}).get("kMRMediaRemoteOptionSkipInterval") == [15]
               for code in (17, 18))


def safari_seek(data):
    """Return the dial's item token and an optional bounded video timeline."""
    if not is_safari(data) or not data.get("title") or data.get("isLiveStream"):
        return 0, None
    item = [data.get(k) for k in ("processIdentifier", "contentItemIdentifier", "title", "artist")]
    token = zlib.crc32(json.dumps(item).encode()) or 1
    # WebKit can publish only Play and Pause for a normal on-demand video.
    # A finite playhead and duration are sufficient to offer bounded jumps.
    elapsed = data.get("elapsedTimeNow")
    duration = data.get("duration")
    if (isinstance(elapsed, (int, float)) and math.isfinite(elapsed) and elapsed >= 0
            and isinstance(duration, (int, float)) and math.isfinite(duration) and duration > 0):
        return token, (elapsed, duration)
    if native_safari_skips(data):
        return token, None
    return 0, None


def playing(data):
    return bool(data.get("playing", data.get("playbackRate", 0)))


def session_image(data):
    cover = data.get("artworkData") or ""
    return cover_bytes(base64.b64decode(cover)) if len(cover) <= 16000000 else b""


def music_image(identity):
    pid, title, artist = identity
    image = artwork("art", pid)
    if image:
        return image
    # Radio tracks may lack a library ID. Query Music specifically even if
    # a different app currently owns the Mac's media keys.
    sessions = json.loads(run(CONTROL, "get", "--bundle-id=com.apple.Music", timeout=10))
    for data in sessions or []:
        if (label(data.get("title")), label(data.get("artist")) or "Apple Music") == (title, artist):
            return session_image(data)
    return b""


def system_track():
    data = json.loads(run(CONTROL, "get", "--now", timeout=10)) or {}
    bundle = data.get("parentApplicationBundleIdentifier") or data.get("bundleIdentifier") or ""
    app = {"com.apple.Music": "Music", "com.spotify.client": "Spotify",
           "com.apple.Safari": "Safari", "com.google.Chrome": "Chrome"}.get(bundle, bundle.split(".")[-1])
    title = label(data.get("title")) or label(app)
    desc = " | ".join(filter(None, [label(data.get("artist")), label(app)]))
    identity = (bundle, label(data.get("title")), label(data.get("artist")))
    return (title, desc[:60], playing(data)), session_image(data), is_safari(data), identity, safari_seek(data)[0]


def catalog(background=False):
    return run("osascript", MUSIC, "preload" if background else "catalog", timeout=20)


def music_track():
    parts = run("osascript", MUSIC, "read").split("\t")
    if len(parts) != 6:
        return ("", "", False), "", "", None
    title, artist, playing, playlist, pid, favorite = parts
    return (label(title) or "Music", (label(artist) or "Apple Music")[:60], playing == "true"), playlist, pid, {"true": True, "false": False}.get(favorite)


def jump_in_safari(token, delta):
    def snapshot():
        return json.loads(run(CONTROL, "get", "--now", "--no-artwork")) or {}

    current = snapshot()
    item, timeline = safari_seek(current)
    if item != token:
        LOG.info("Safari jump cancelled after player or video changed.")
        return
    native = native_safari_skips(current)
    if timeline:
        elapsed, duration = timeline
        target = max(0, min(duration, elapsed + delta))
    if native:
        # WebKit advertises SkipForward and SkipBackward separately from
        # scrubbing. Use these only when the reported interval is 15 s.
        try:
            run(CONTROL, "send", "17" if delta > 0 else "18")
        except subprocess.CalledProcessError:
            if not timeline:
                raise
        if not timeline:
            LOG.info("Safari jump sent. Player has no timeline for verification.")
            return
        time.sleep(.3)
        after = snapshot()
        same, position = safari_seek(after)
        if same != token or not position:
            return
        if abs(position[0] - target) <= 2:
            LOG.info("Safari jump confirmed by the player.")
            return
        if abs(position[0] - elapsed) > 2 or playing(current) != playing(after):
            LOG.info("Safari position changed independently. Skipping retry.")
            return
        # A late success must not cause a second relative jump. Use the
        # original bounded destination, not the newly observed position.
        LOG.info("Safari jump not reflected in timeline. Trying original destination.")
    def youtube_jump(info, pos):
        if not SAFARI_VIDEO or "com.apple.Safari" not in (info.get("bundleIdentifier"), info.get("parentApplicationBundleIdentifier")):
            return False
        result = safari_video.move(run, pos[0], pos[1], playing(info), target)
        if result != "sent":
            LOG.info("Safari YouTube control %s.", result)
            return result in ("ambiguous", "unseekable")
        time.sleep(.25)
        same, observed = safari_seek(snapshot())
        if same == token and observed and abs(observed[0] - target) <= 2:
            LOG.info("Safari YouTube jump confirmed by the player.")
        else:
            LOG.info("Safari YouTube jump sent without confirmation.")
        return True

    # Vinegar can expose only Play and Pause. macOS accepts seek requests
    # for these sessions without moving the playhead.
    direct_first = SAFARI_VIDEO and not native and not any(
        isinstance(c, dict) and c.get("id") == 24 and c.get("enabled")
        for c in current.get("supportedCommands") or [])
    if direct_first:
        if youtube_jump(current, timeline):
            return
        # Safari automation may have waited for a permission prompt.
        after = snapshot()
        same, position = safari_seek(after)
        if (same != token or not position or abs(position[0] - elapsed) > 2
                or playing(current) != playing(after)):
            return
    try:
        run(CONTROL, "seek", str(target))
    except subprocess.CalledProcessError:
        LOG.info("Mac timeline command declined.")
    time.sleep(.3)
    after = snapshot()
    same, position = safari_seek(after)
    if same == token and position:
        if abs(position[0] - target) <= 2:
            LOG.info("Safari timeline seek confirmed by the player.")
        elif (not direct_first and abs(position[0] - elapsed) <= 2
              and playing(current) == playing(after) and youtube_jump(after, position)):
            return
        else:
            LOG.warning("Safari timeline seek did not reach its destination.")


def transport(op, source, pid=None, safari=False, token=0):
    if op in ("star", "unstar"):
        if source and pid and PID.fullmatch(pid):
            state = run("osascript", MUSIC, op, pid).strip().lower()
            if state in ("true", "false"):
                return pid, state == "true"
        return
    if op in ("back15", "forward15"):
        if not source and safari and token:
            jump_in_safari(token, 15 if op == "forward15" else -15)
    elif op == "list":
        if pid and PID.fullmatch(pid):
            run("osascript", MUSIC, "list", pid)
        elif source and pid and STATION.fullmatch(pid):
            url = pid.replace("https://", "music://", 1)
            run("/usr/bin/open", "-g", "-b", "com.apple.Music", url + ("&" if "?" in url else "?") + "play=1")
    elif source:
        run("osascript", MUSIC, op)
    elif safari:
        # Use the live session, not the last one-second artwork poll. Safari
        # advertises Play and Pause separately, without TogglePlayPause.
        if op != "toggle":
            return
        current = json.loads(run(CONTROL, "get", "--no-artwork")) or {}
        if is_safari(current):
            run(CONTROL, "pause" if playing(current) else "play")
    else:
        run(CONTROL, {"toggle": "toggle-play-pause", "next": "next-track", "previous": "previous-track"}[op])


class MediaBridge:
    """All serial processing stays on one thread. Slow Music queries never block volume."""
    def __init__(self, pool, library=None):
        self.pool = pool
        self.library = library or Library()
        self.partial = b""
        self.reset()

    def reset(self):
        for job in getattr(self, "jobs", {}).values():
            job.cancel()
        self.jobs = {}
        self.host = secrets.randbelow(0xffffffff) + 1
        self.session = None
        self.view = self.expires = self.ack = self.seq = 0
        self.last_packet = None
        self.safari = False
        self.favorite, self.favorite_key = None, 0
        self.pre_favorite_read = None
        self.seek15 = 0
        self.level, self.muted = -1, False
        self.tracks = [["", "", False, 0], ["", "", False, 0]]
        self.lists, self.pids, self.images = [], {}, {}
        self.music_id, self.now_id, self.cover_queue = None, None, []
        self.next_id = self.playlist = None
        self.predicting = None
        self.retry_delay = 1
        self.loaded = False
        self.due = {}
        self.pending = b""
        self.changes = []
        self.art_request = None
        self.last_state = None

    def store(self, slot, image):
        key = (zlib.crc32(image) or 1) if image else 0
        self.images[slot] = (key, image)
        if slot < 2:
            self.tracks[slot][3] = key
        elif slot - 2 < len(self.lists):
            self.lists[slot - 2][2] = key

    def receive(self, data, now):
        if self.session is not None and now >= self.expires:
            self.reset()
            self.partial = b""
        *lines, self.partial = (self.partial + data).split(b"\n")
        self.partial = self.partial[-512:]
        for line in lines:
            if b"WAVE1 OFFICE " in line or b"WAVE1 HOME" in line:
                if self.session is not None:
                    self.reset()
                continue
            hello = HELLO.search(line)
            if hello and int(hello[1], 16):
                session, view = int(hello[1], 16), int(hello[2])
                if self.session != session:
                    self.reset()
                    self.session = session
                if view != self.view:
                    self.due["send"] = self.due["now"] = self.due["music"] = 0
                    if view == 3:
                        self.due["catalog"] = 0
                self.view, self.expires = view, now + 3
                continue
            if self.session is None:
                continue
            ack = CONNECTED.search(line)
            if ack and int(ack[1], 16) == self.session and int(ack[2], 16) == self.host:
                LOG.info("Dial confirmed Mac media over USB.")
                continue
            done = ART_DONE.search(line)
            if done and int(done[1], 16) == self.session and int(done[2], 16) == self.host:
                slot = int(done[4])
                if self.images.get(slot, (0,))[0] == int(done[3], 16):
                    LOG.info("Dial verified complete artwork for slot %d. Selected player %d.", slot, int(done[5]))
                continue
            art = ART.search(line)
            if art and int(art[1], 16) == self.session and int(art[2], 16) == self.host:
                self.art_request = int(art[3], 16), int(art[4]), int(art[5])
            cmd = COMMAND.search(line)
            if not cmd or int(cmd[1], 16) != self.session or int(cmd[2], 16) != self.host:
                continue
            seq, source, op, arg = int(cmd[3]), int(cmd[4]), cmd[5].decode(), int(cmd[6])
            if not self.seq < seq <= 0xffffffff:
                continue
            if (op == "level" and arg > 100) or (op == "mute" and arg > 1):
                continue
            if op == "list" and (not source or arg not in self.pids):
                continue
            if op in ("back15", "forward15") and (source or not self.safari or not arg or arg != self.seek15):
                LOG.info("Ignored stale Safari jump from the dial.")
                continue
            favorite_op = op in ("star", "unstar")
            if favorite_op and (not source or not arg or arg != self.favorite_key
                                or self.favorite is not (op == "unstar")):
                continue
            self.seq = seq
            if self.changes and self.changes[-1][0] == op == "level":
                self.changes.pop()
            if len(self.changes) < 12:
                self.changes.append((op, source, arg, seq, now, self.music_id[0] if favorite_op else self.pids.get(arg), self.safari))

    def active_player(self):
        # Prefer a playing Music track even if a browser also plays audio.
        if self.tracks[1][2]:
            return 1
        if self.now_id and self.tracks[0][2]:
            return int(self.now_id[0] == "com.apple.Music")
        return -1

    def now_is_music(self):
        # The owning app identifies the session even while paused. Keep
        # system controls available until Music has supplied its own track.
        return bool(self.now_id and self.now_id[0] == "com.apple.Music" and self.tracks[1][0])

    def packet(self):
        # Match the firmware's fixed UTF-8 buffers including the trailing NUL.
        # Keep identities unabridged on the host for matching artwork and seeks.
        def clip(text, size):
            return text.encode("utf-8")[:size - 1].decode("utf-8", "ignore")

        tracks = [[clip(name, 64), clip(detail, 64), playing, art]
                  for name, detail, playing, art in self.tracks]
        lists = [[key, clip(name, 48), art] for key, name, art in self.lists]
        return wire(self.session, {"mac": dict(host=self.host, level=self.level, mute=self.muted,
                    ack=self.ack, fav=self.favorite_key, starred=self.favorite is True, tracks=tracks, lists=lists, loaded=self.loaded,
                    safari=self.safari, seek15=self.seek15, active=self.active_player(), nowIsMusic=self.now_is_music(),
                    nextArt=self.images.get(NEXT_SLOT, (0,))[0])})

    def art_packet(self):
        key, slot, band = self.art_request
        self.art_request = None
        current, image = self.images.get(slot, (0, b""))
        if not current or current != key:
            return b""
        if band == 5:
            LOG.info("Dial requested final artwork band for slot %d.", slot)
        stripe = image[band*6912:(band+1)*6912]
        return wire(self.session, {"art": f"{self.host:08x}{key:08x}{slot}{band}" + stripe.hex()})

    def task(self, name, now, delay, func, *args):
        if name not in self.jobs and now >= self.due.get(name, 0):
            self.jobs[name] = self.pool.submit(func, *args)
            self.due[name] = now + delay

    def share_art(self):
        # The system player often omits artwork for Music. Never borrow an
        # image from a browser or from the previous track during a change.
        if not self.now_id or not self.music_id:
            return
        bundle, title, artist = self.now_id
        if bundle != "com.apple.Music" or not title or (title, artist or "Apple Music") != self.music_id[1:]:
            return
        for src, dest in ((1, 0), (0, 1)):
            if self.tracks[src][3] and not self.tracks[dest][3]:
                self.store(dest, self.images[src][1])

    def accept(self, name, result):
        if name == "audio":
            self.level, self.muted = result
            self.ack = self.sound_seq
        elif name == "transport":
            self.due["music"] = self.due["now"] = 0
            # The Music script reads the property back after writing. Send
            # that answer immediately, only for the track it belongs to.
            if result and self.music_id and self.music_id[0] == result[0] and self.favorite_key:
                self.favorite = result[1]
                self.pre_favorite_read = self.jobs.get("music")
        elif name == "now":
            track, art, self.safari, identity, self.seek15 = result
            self.tracks[0][:3] = track
            if art or identity != self.now_id:
                self.store(0, art)
            self.now_id = identity
            self.share_art()
        elif name == "music":
            track, playlist, pid = result[:3]
            self.favorite = result[3] if len(result)>3 and pid and PID.fullmatch(pid) else None
            self.favorite_key = (zlib.crc32(pid.encode()) or 1) if self.favorite is not None else 0
            self.tracks[1][:3] = track
            if track[2]:
                self.library.observed(playlist, pid)
            identity = (pid, *track[:2])
            if (identity, playlist) != (self.music_id, self.playlist):
                if identity != self.music_id:
                    hit = self.next_id == identity
                    self.store(1, self.images[NEXT_SLOT][1] if hit else b"")
                    if hit:
                        LOG.info("Matched preloaded Music cover.")
                    self.due["track_art"] = 0
                    self.retry_delay = 1
                self.music_id = identity
                self.playlist = playlist
                self.next_id = None
                self.store(NEXT_SLOT, b"")
            self.share_art()
        elif name == "upcoming":
            if self.predicting == (self.music_id, self.playlist):
                self.next_id, image = result
                self.store(NEXT_SLOT, image)
        elif name == "track_art":
            if self.loading_track == self.music_id and result:
                self.store(1, result)
                self.share_art()
        elif name == "catalog":
            rows = self.library.choose(result)
            cached = {pid:self.images.get(i+2,(0,b""))[1] for i,pid in enumerate(self.pids.values())}
            self.pids.clear()
            self.lists.clear()
            self.cover_queue.clear()
            for pid, title, _ in rows:
                key = zlib.crc32(pid.encode()) or 1
                if key in self.pids:
                    continue
                self.pids[key] = pid
                self.lists.append([key, title, 0])
                slot = 1 + len(self.lists)
                if STATION.fullmatch(pid):
                    self.store(slot, self.library.station_image)
                else:
                    self.store(slot, cached.get(pid, b""))
                    self.cover_queue.append((slot, pid))
            self.loaded = True
        elif name == "cover":
            slot, pid = self.loading
            if result and list(self.pids.values())[slot-2:slot-1] == [pid]:
                self.store(slot, result)

    def poll(self, now):
        for name, job in list(self.jobs.items()):
            if not job.done():
                continue
            del self.jobs[name]
            if job is self.pre_favorite_read:
                # This poll started before Music confirmed the edit.
                self.pre_favorite_read = None
                continue
            try:
                self.accept(name, job.result())
            except (OSError, ValueError, TypeError, AttributeError, subprocess.SubprocessError):
                if name == "audio":
                    self.level = -1
                elif name == "catalog" and not self.loaded:
                    self.accept("catalog", "")
                elif name == "now":
                    if not self.now_id:
                        self.accept(name, (("", "Now Playing offline", False), b"", False, None, 0))
                elif name == "transport":
                    LOG.warning("Playback command failed. Refreshing player state.")
                    self.due["music"] = self.due["now"] = 0
                elif name == "music":
                    self.accept(name, (("", "Check Music access", False), "", ""))
        while self.changes and now - self.changes[0][4] > 1.2:
            self.changes.pop(0)
        if self.changes:
            op, source, arg, seq, _, pid, safari = self.changes[0]
            sound = op in ("level", "mute")
            name = "audio" if sound else "transport"
            if name not in self.jobs:
                self.changes.pop(0)
                self.due[name] = 0
                if sound:
                    self.sound_seq = seq
                    self.task(name, now, .5, audio, op, arg)
                else:
                    self.task(name, now, 0, transport, op, source, pid, safari, arg)
        if "audio" not in self.jobs:
            self.sound_seq = self.ack
            self.task("audio", now, .8 if self.view else 4, audio)
        self.task("now", now, 1 if self.view in (1, 2) else 5, system_track)
        # Read Music independently even when another app owns Now Playing.
        self.task("music", now, 1 if self.view in (1, 2) else 5, music_track)
        if ((self.view in (1, 2) or self.tracks[1][2] or self.retry_delay == 1)
                and self.music_id and self.music_id[1]
                and not self.tracks[1][3] and "track_art" not in self.jobs
                and now >= self.due.get("track_art", 0)):
            self.loading_track = self.music_id
            self.task("track_art", now, self.retry_delay, music_image, self.music_id)
            self.retry_delay = min(5, self.retry_delay * 2)
        if self.view == 3 or (self.music_id and self.music_id[1]):
            self.task("catalog", now, 120, catalog, self.view != 3)
        # Look ahead once per playlist track. Radio has no playlist to query.
        if (self.playlist and PID.fullmatch(self.music_id[0]) and self.tracks[1][3]
                and "upcoming" not in self.jobs and self.predicting != (self.music_id, self.playlist)):
            self.predicting = (self.music_id, self.playlist)
            self.task("upcoming", now, 0, upcoming, self.music_id[0])
        if self.cover_queue and "cover" not in self.jobs:
            self.loading = slot, pid = self.cover_queue.pop(0)
            self.task("cover", now, 0, artwork, "cover", pid)
        if not self.pending:
            state = (self.active_player(), bool(self.tracks[1][0]), bool(self.tracks[1][3]),
                     self.now_is_music(), bool(self.seek15))
            if state != self.last_state:
                LOG.info("Playing source %d. Music metadata %s, artwork %s, Music owns Now Playing %s. Safari seek controls %s.", *state)
                self.last_state = state
            packet = self.packet()
            if packet != self.last_packet or now >= self.due.get("send", 0):
                self.pending = self.last_packet = packet
                self.due["send"] = now + .9
            elif self.art_request:
                self.pending = self.art_packet()

    def step(self, port, data):
        now = time.monotonic()
        self.receive(data, now)
        if self.session is None:
            return False
        self.poll(now)
        if self.pending:
            chunk = self.pending[:256]
            if port.write(chunk) != len(chunk):
                raise OSError("Incomplete USB write")
            self.pending = self.pending[len(chunk):]
        return True
