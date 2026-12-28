#!/usr/bin/env python3
"""Cut one MP3 of many songs into a file a song, at the silences between them, for the soundtrack folder.

The cuts are at MP3 frames, without encoding again.  Without --names the pieces are listed, with their times; with it,
piece n is written as DIR/<name n>.mp3, under the game's name of the song (constants/common/music.s of the disassembly,
lower case: mus_overworld), "-" for one to leave out.  A name NAME@SECONDS starts the piece that many seconds later.

usage: split_soundtrack.py FILE.mp3 [--names mus_nayru,-,mus_overworld,... --out DIR] [--noise DB] [--gap SECONDS]
needs ffmpeg
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path

LEAD = 0.05       # seconds of the silence kept before a piece
SHORTEST = 1.0    # a shorter piece is a noise between two silences


def pieces(source: Path, noise: float, gap: float) -> list[tuple[float, float]]:
    """(start, end) of what lies between the silences of at least `gap` seconds under `noise` dB."""
    run = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", str(source), "-af", f"silencedetect=noise={noise}dB:d={gap}", "-f", "null", "-"],
                         capture_output=True, text=True, errors="replace")
    if run.returncode:
        raise SystemExit(f"{source}: ffmpeg cannot read it\n{run.stderr[-500:]}")
    length = re.search(r"Duration: (\d+):(\d+):([\d.]+)", run.stderr)
    if not length:
        raise SystemExit(f"{source}: ffmpeg gives no duration")
    total = int(length[1]) * 3600 + int(length[2]) * 60 + float(length[3])
    out, at = [], 0.0
    for kind, value in re.findall(r"silence_(start|end): (-?[\d.]+)", run.stderr):
        if kind == "start":
            if float(value) - at >= SHORTEST:
                out.append((at, float(value)))
            at = total
        else:
            at = float(value)
    if total - at >= SHORTEST:
        out.append((at, total))
    return out


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("source", type=Path)
    parser.add_argument("--names")
    parser.add_argument("--out", type=Path)
    parser.add_argument("--noise", type=float, default=-50.0)
    parser.add_argument("--gap", type=float, default=0.9)
    options = parser.parse_args()
    found = pieces(options.source, options.noise, options.gap)
    names = options.names.split(",") if options.names else []
    if names and (len(names) != len(found) or not options.out):
        raise SystemExit(f"{len(found)} pieces, {len(names)} names{'' if options.out else ', and no --out'}")
    for number, (start, end) in enumerate(found, 1):
        name, _, later = (names[number - 1] if names else "").partition("@")
        print(f"{number:3} {start:8.2f} to {end:8.2f} s, {end - start:6.2f} s  {name}")
        if not name or name == "-":
            continue
        if not re.fullmatch(r"[a-z0-9_]+", name):
            raise SystemExit(f"{name}: not the name of a song")
        start += float(later) if later else 0.0
        options.out.mkdir(parents=True, exist_ok=True)
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-ss", f"{max(0.0, start - LEAD):.3f}", "-t", f"{end - start + LEAD + 0.1:.3f}", "-i", str(options.source),
                        "-map", "0:a:0", "-c", "copy", "-map_metadata", "-1", str(options.out / f"{name}.mp3")], check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
