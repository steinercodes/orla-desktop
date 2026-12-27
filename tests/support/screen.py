"""Screen captures of the nested session and small pixel helpers, using only GLib libraries."""

import os
import threading
import time

import gi

gi.require_version("GdkPixbuf", "2.0")
gi.require_version("Gio", "2.0")
from gi.repository import GdkPixbuf, Gio, GLib  # noqa: E402


RGB_FIRST_FORMATS = (16, 17, 18)  # QImage::Format_RGBX8888 and its alpha variants.


class Image:
    """Tightly packed 8-bit RGB."""

    def __init__(self, width, height, data):
        self.width, self.height, self.data = width, height, bytes(data)

    @classmethod
    def load(cls, path):
        pixbuf = GdkPixbuf.Pixbuf.new_from_file(str(path))
        width, height, stride = pixbuf.get_width(), pixbuf.get_height(), pixbuf.get_rowstride()
        channels, source = pixbuf.get_n_channels(), pixbuf.get_pixels()
        data = bytearray(width * height * 3)
        for channel in range(3):
            data[channel::3] = b"".join(
                source[y * stride + channel:y * stride + width * channels:channels] for y in range(height))
        return cls(width, height, data)

    def save(self, path):
        GdkPixbuf.Pixbuf.new_from_bytes(
            GLib.Bytes.new(self.data), GdkPixbuf.Colorspace.RGB, False, 8,
            self.width, self.height, self.width * 3).savev(str(path), "png", [], [])

    def pixel(self, x, y):
        start = (y * self.width + x) * 3
        return tuple(self.data[start:start + 3])

    def row(self, x, y, width):
        start = (y * self.width + x) * 3
        return self.data[start:start + width * 3]

    def mean(self, x, y, width, height):
        rows = b"".join(self.row(x, line, width) for line in range(y, y + height))
        return tuple(sum(rows[channel::3]) / (width * height) for channel in range(3))

    def same_as(self, other):
        """Some points of two equal screens differ by one level, from how KWin rounds the colors of the edges of letters."""
        if self.data == other.data:
            return True
        if (self.width, self.height) != (other.width, other.height):
            return False
        rows = ((self.row(0, y, self.width), other.row(0, y, self.width)) for y in range(self.height))
        return all(abs(a - b) <= 1 for one, two in rows if one != two for a, b in zip(one, two))

    def crop(self, x, y, width, height):
        return Image(width, height, b"".join(self.row(x, line, width) for line in range(y, y + height)))


def stacked(images, gap=6):
    """Images of equal width, one above the other."""
    width = images[0].width
    separator = bytes((255, 0, 255)) * width * gap
    return Image(width, sum(image.height for image in images) + gap * (len(images) - 1),
                 separator.join(image.data for image in images))


def settled_capture(session, output=None):
    """Two equal captures in a row, so that no pending frame is measured."""
    previous = capture(session, output)
    for _ in range(30):
        time.sleep(0.15)
        current = capture(session, output)
        if current.data == previous.data:
            return current
        previous = current
    raise AssertionError("The screen never settled")


def capture(session, output=None, pointer=False):
    """The whole workspace, or one named monitor in its real resolution."""
    flags = Gio.DBusConnectionFlags
    bus = Gio.DBusConnection.new_for_address_sync(
        session.bus, flags.AUTHENTICATION_CLIENT | flags.MESSAGE_BUS_CONNECTION, None, None)
    read_end, write_end = os.pipe()
    descriptors = Gio.UnixFDList.new()
    index = descriptors.append(write_end)
    os.close(write_end)
    received = bytearray()

    def drain():
        while chunk := os.read(read_end, 1 << 20):
            received.extend(chunk)

    reader = threading.Thread(target=drain, daemon=True)
    reader.start()
    reply, _ = bus.call_with_unix_fd_list_sync(
        "org.kde.KWin", "/org/kde/KWin/ScreenShot2", "org.kde.KWin.ScreenShot2",
        "CaptureScreen" if output else "CaptureWorkspace",
        GLib.Variant("(sa{sv}h)", (output, {"native-resolution": GLib.Variant("b", True)}, index)) if output
        else GLib.Variant("(a{sv}h)", ({"include-cursor": GLib.Variant("b", pointer)}, index)), None, Gio.DBusCallFlags.NONE, 5000, descriptors, None)
    del descriptors
    reader.join(5)
    os.close(read_end)
    bus.close_sync(None)

    info = reply.unpack()[0]
    width, height, stride = info["width"], info["height"], info["stride"]
    if info["format"] not in RGB_FIRST_FORMATS:
        raise AssertionError(f"Unexpected pixel format: {info['format']}")
    if len(received) != stride * height:
        raise AssertionError(f"Incomplete capture: {len(received)} of {stride * height} bytes")
    pixels = b"".join(received[y * stride:y * stride + width * 4] for y in range(height))
    data = bytearray(width * height * 3)
    for channel in range(3):
        data[channel::3] = pixels[channel::4]
    return Image(width, height, data)
