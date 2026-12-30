"""Scoped fallback for YouTube players that ignore macOS timeline commands."""
import json
import subprocess


# Restrict both the Apple event and the in-page operation to YouTube watch
# pages. Check again when writing because a tab can change during the scan.
SCRIPT = """
on run argv
    if application "Safari" is not running then return "inactive"
    set matchScript to item 1 of argv
    set moveScript to item 2 of argv
    set candidate to missing value
    tell application "Safari"
        repeat with w in windows
            repeat with t in (tabs of w whose URL starts with "https://www.youtube.com/watch?")
                set statusText to do JavaScript matchScript in t
                if statusText is "ambiguous" then return "ambiguous"
                if statusText is "match" then
                    if candidate is not missing value then return "ambiguous"
                    set candidate to contents of t
                end if
            end repeat
        end repeat
        if candidate is missing value then return "unmatched"
        return do JavaScript moveScript in candidate
    end tell
end run
"""

VIDEO = """
((elapsed, duration, playing, target) => {
    if (location.origin !== 'https://www.youtube.com' || location.pathname !== '/watch')
        return 'unmatched';
    const matches = [...document.querySelectorAll('video')].filter(v =>
        !v.ended && !v.paused === playing && Math.abs(v.duration - duration) < 0.5 &&
        Math.abs(v.currentTime - elapsed) < 2);
    if (matches.length !== 1) return matches.length ? 'ambiguous' : 'unmatched';
    if (target === null) return 'match';
    const v = matches[0];
    for (let i = 0; i < v.seekable.length; i++) {
        if (v.seekable.start(i) <= target && target <= v.seekable.end(i)) {
            v.currentTime = target;
            return 'sent';
        }
    }
    return 'unseekable';
})
"""


def move(run, elapsed, duration, playing, target):
    def script(dest):
        args = json.dumps([elapsed, duration, playing, dest], allow_nan=False)
        return VIDEO + '(...' + args + ')'
    try:
        return run("osascript", "-e", SCRIPT, script(None), script(target), timeout=3)
    except (subprocess.SubprocessError, OSError):
        return "blocked"
