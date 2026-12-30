"""Direct control of the current default Mac output, including USB hot swaps."""
import ctypes as c
from functools import lru_cache
import math


UInt = c.c_uint32
Address = UInt * 3  # selector, scope, main element


def address(selector, scope=b"outp"):
    return Address(int.from_bytes(selector, "big"), int.from_bytes(scope, "big"), 0)


DEFAULT_OUTPUT = address(b"dOut", b"glob")
VOLUME = address(b"vmvc")  # virtual main volume preserves channel balance
MUTE = address(b"mute")


@lru_cache(maxsize=1)
def core_audio():
    lib = c.CDLL("/System/Library/Frameworks/CoreAudio.framework/CoreAudio")
    common = (UInt, c.POINTER(Address), UInt, c.c_void_p)
    lib.AudioObjectGetPropertyData.argtypes = (*common, c.POINTER(UInt), c.c_void_p)
    lib.AudioObjectSetPropertyData.argtypes = (*common, UInt, c.c_void_p)
    lib.AudioObjectIsPropertySettable.argtypes = (UInt, c.POINTER(Address), c.POINTER(c.c_ubyte))
    return lib


def read(device, prop, kind):
    data = kind()
    size = UInt(c.sizeof(data))
    if core_audio().AudioObjectGetPropertyData(device, c.byref(prop), 0, None,
                                              c.byref(size), c.byref(data)) or size.value != c.sizeof(data):
        raise OSError("Output property unavailable")
    return data.value


def writable(device, prop):
    allowed = c.c_ubyte()
    status = core_audio().AudioObjectIsPropertySettable(device, c.byref(prop), c.byref(allowed))
    return not status and bool(allowed.value)


def write(device, prop, data):
    if core_audio().AudioObjectSetPropertyData(device, c.byref(prop), 0, None, c.sizeof(data), c.byref(data)):
        raise OSError("Output control unavailable")


def volume(level=None):
    if level is not None and not 0 <= level <= 100:
        raise ValueError("Invalid output volume")
    device = read(1, DEFAULT_OUTPUT, UInt)
    if not device or not writable(device, VOLUME):
        raise OSError("No adjustable main output")
    muted = bool(read(device, MUTE, UInt))
    if level is None:
        scalar = read(device, VOLUME, c.c_float)
        if not math.isfinite(scalar) or not 0 <= scalar <= 1:
            raise OSError("Invalid output volume")
        return round(100 * scalar), muted
    if muted and level and not writable(device, MUTE):
        raise OSError("Output mute is read-only")
    write(device, VOLUME, c.c_float(level / 100))
    if muted and level:
        write(device, MUTE, UInt(0))
    # Hardware can report the old value just after a write. Acknowledge
    # the accepted level now and reconcile at the next idle audio poll.
    return level, level == 0
