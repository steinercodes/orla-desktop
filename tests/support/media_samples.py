#!/usr/bin/env python3
"""Music and videos for the tests, made here with the ffmpeg that Qt already needs. They have a tone, and nothing more.

Usage: media_samples.py HOME CONFIG    Fills the home as in the prototype that was measured, with some others.
       media_samples.py --files FOLDER Writes one of each type that Orla plays, and some that are damaged.
"""

from pathlib import Path
import subprocess
import sys

BY = "Orla Sintetizador"
SONGS = [("Farol", 91, 220), ("Maré Baixa", 87, 330), ("Sal e Sol", 80, 440), ("Vento Sul", 101, 550)]
FILMS = [("Maré Alta", 48), ("Travessia Noturna", 60)]


def ffmpeg(*arguments):
    subprocess.run(["ffmpeg", "-v", "error", "-nostdin", "-y", *map(str, arguments)], check=True, stdin=subprocess.DEVNULL)


def tone(seconds, frequency=440):
    return "-f", "lavfi", "-i", f"sine=frequency={frequency}:duration={seconds}"


def picture(seconds, size="320x180", rate=10):
    return "-f", "lavfi", "-i", f"testsrc2=size={size}:rate={rate}:duration={seconds}"


def about(title, by=BY):
    return "-metadata", f"title={title}", "-metadata", f"artist={by}"


def song(path, title, seconds, frequency=440, by=BY):
    ffmpeg(*tone(seconds, frequency), "-c:a", "libopus", "-b:a", "16k", *about(title, by), path)


def film(path, title, seconds, size="320x180"):
    ffmpeg(*picture(seconds, size), *tone(seconds), "-c:v", "libvpx", "-b:v", "200k", "-deadline", "realtime", "-cpu-used", "8",
           "-c:a", "libopus", "-b:a", "16k", "-shortest", *about(title), path)


# One of each type that Orla plays: its file, and how ffmpeg writes it.
AUDIO = {
    "audio/mpeg": ("a.mp3", "-c:a", "libmp3lame"),
    "audio/ogg": ("a.ogg", "-c:a", "libvorbis"),
    "audio/flac": ("a.flac", "-c:a", "flac"),
    "audio/mp4": ("a.m4a", "-c:a", "aac"),
    "audio/aac": ("a.aac", "-c:a", "aac"),
    "audio/vnd.wave": ("a.wav", "-c:a", "pcm_s16le"),
    "audio/x-aiff": ("a.aiff", "-c:a", "pcm_s16be"),
    "audio/x-ms-wma": ("a.wma", "-c:a", "wmav2"),
    "audio/matroska": ("a.mka", "-c:a", "libopus"),
    "audio/x-wavpack": ("a.wv", "-c:a", "wavpack"),
}
VIDEO = {
    "video/mp4": ("v.mp4", "-c:v", "libx264", "-c:a", "aac"),
    "video/matroska": ("v.mkv", "-c:v", "libx264", "-c:a", "libopus"),
    "video/webm": ("v.webm", "-c:v", "libvpx-vp9", "-c:a", "libopus"),
    "video/ogg": ("v.ogv", "-c:v", "libtheora", "-c:a", "libvorbis"),
    "video/quicktime": ("v.mov", "-c:v", "libx264", "-c:a", "aac"),
    "video/mpeg": ("v.mpg", "-c:v", "mpeg2video", "-c:a", "mp2"),
    "video/mp2t": ("v.m2ts", "-c:v", "libx264", "-c:a", "aac"),
    "video/vnd.avi": ("v.avi", "-c:v", "mpeg4", "-c:a", "libmp3lame"),
    "video/x-ms-wmv": ("v.wmv", "-c:v", "wmv2", "-c:a", "wmav2"),
    "video/3gpp": ("v.3gp", "-c:v", "mpeg4", "-c:a", "aac"),
    "video/x-flv": ("v.flv", "-c:v", "flv", "-c:a", "libmp3lame", "-ar", "44100"),
}


def one_of_each(folder):
    """A second of every type, each one in a folder with the name of its type."""
    for kind, (name, *how) in (AUDIO | VIDEO).items():
        place = Path(folder) / kind
        place.mkdir(parents=True, exist_ok=True)
        ffmpeg(*(picture(1, "176x144", 25) if kind in VIDEO else ()), *tone(1), *how, *about(name), place / name)


def damaged(folder):
    """Files that are not what they say, or that point to somewhere else."""
    folder = Path(folder)
    folder.mkdir(parents=True, exist_ok=True)
    song(folder / "whole.ogg", "Inteira", 2)
    whole = (folder / "whole.ogg").read_bytes()
    (folder / "cut.ogg").write_bytes(whole[:len(whole) // 3])
    (folder / "empty.mp3").write_bytes(b"")
    (folder / "noise.mp3").write_bytes(bytes((i * 7919 + i // 3) % 256 for i in range(20000)))
    (folder / "text.mp3").write_text("Isto não é uma música.\n" * 40)
    changed = bytearray(whole)
    for i in range(300, len(changed), 97):
        changed[i] ^= 0x5A
    (folder / "changed.ogg").write_bytes(changed)
    # A cover is not a video.
    ffmpeg("-f", "lavfi", "-i", "color=red:size=64x64:duration=1", "-frames:v", "1", folder / "cover.png")
    ffmpeg(*tone(1), "-i", folder / "cover.png", "-map", "0", "-map", "1", "-c:a", "libmp3lame", "-c:v", "copy",
           "-disposition:v", "attached_pic", folder / "cover.mp3")


def like_the_prototype(home, config):
    """The home that tests/visual/make_player_reference.py measured, and some others in the folder of downloads."""
    home = Path(home)
    music, videos, downloads = home / "Músicas", home / "Vídeos", home / "Downloads"
    for folder in (music, videos, downloads):
        folder.mkdir(parents=True, exist_ok=True)
    (Path(config) / "user-dirs.dirs").write_text(
        f'XDG_MUSIC_DIR="{music}"\nXDG_VIDEOS_DIR="{videos}"\nXDG_DOWNLOAD_DIR="{downloads}"\n')
    for title, seconds, frequency in SONGS:
        song(music / f"{title}.ogg", title, seconds, frequency)
    for title, seconds in FILMS:
        film(videos / f"{title}.webm", title, seconds)
    song(downloads / "01 - De fora.ogg", "Uma de fora", 4, by="Outra pessoa")
    # Without anything written in it.
    ffmpeg(*tone(3), "-c:a", "pcm_s16le", "-map_metadata", "-1", downloads / "Sem etiqueta.wav")
    film(downloads / "Alto.webm", "Alto", 3, "180x320")
    (downloads / "Estragada.mp3").write_bytes(bytes(range(256)) * 40)
    (downloads / "Texto.txt").write_text("Um texto\n")


if __name__ == "__main__":
    if sys.argv[1] == "--files":
        one_of_each(Path(sys.argv[2]) / "types")
        damaged(Path(sys.argv[2]) / "damaged")
    else:
        like_the_prototype(*sys.argv[1:3])
