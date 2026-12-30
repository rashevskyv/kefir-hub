"""Generate the films and songs of the docs screenshots (own drawings, no third-party art). Needs Pillow and ffmpeg.

    python tools/docs/make_demo_media.py

docs/site/fixtures/sdmc/films: short films, one with a cover inside. docs/site/fixtures/sdmc/music: songs with and without a cover.
"""
import math
import pathlib
import random
import subprocess
import tempfile

from PIL import Image, ImageDraw

from make_demo_images import centred, colour, gradient

SD = pathlib.Path(__file__).resolve().parents[2] / "docs/site/fixtures/sdmc"
SCENE_SEC = 12
FILMS = {  # file: (scenes, cover inside)
    "Geese Over the Lake.mp4": (10, False),
    "The Last Tram.mkv": (8, True),
    "Varenyk Express.mp4": (12, False),
    "Winter in Poltava.mkv": (11, False),
}
SONGS = {  # file: (artist or "", seconds)
    "Goose March.mp3": ("The Honkers", 150),
    "Samovar Blues.mp3": ("Turbo Samovar", 190),
    "Tram No. 7.m4a": ("Night Depot", 215),
    "Rain on the Roof.mp3": ("", 120),
}


def landscape(seed, w=960, h=540):
    rnd = random.Random(seed)
    im, d = gradient((w, h), seed)
    x, y, r = rnd.uniform(0.2, 0.8) * w, rnd.uniform(0.2, 0.45) * h, h * rnd.uniform(0.08, 0.16)
    d.ellipse([x - r, y - r, x + r, y + r], fill=colour(seed + "sun", 0.2, 1.0))
    for layer in range(3):
        base, wave, shift = h * (0.55 + layer * 0.14), h * rnd.uniform(0.04, 0.09), rnd.uniform(0, 6)
        hill = [(px, base + wave * math.sin(px / w * (4 + layer * 2) + shift)) for px in range(0, w + 8, 8)]
        d.polygon(hill + [(w, h), (0, h)], fill=colour(seed + "hill", 0.6, 0.6 - layer * 0.17))
    for _ in range(rnd.randint(4, 8)):  # birds
        px, py, s = rnd.uniform(0.05, 0.95) * w, rnd.uniform(0.08, 0.5) * h, rnd.uniform(8, 20)
        d.line([(px - s, py - s * 0.5), (px, py), (px + s, py - s * 0.5)], fill=(25, 25, 35), width=4, joint="curve")
    return im


def cover(title, artist, w=600, h=600):
    im = landscape(title, w, h)
    d = ImageDraw.Draw(im)
    centred(d, title, h * 0.08, h // 10, w)
    if artist:
        centred(d, artist, h * 0.84, h // 16, w)
    return im


def run(*args):
    subprocess.run(["ffmpeg", "-v", "error", "-y", *map(str, args)], check=True)


def main():
    (SD / "films").mkdir(exist_ok=True)
    (SD / "music").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        tmp = pathlib.Path(tmp)
        for name, (scenes, has_cover) in FILMS.items():
            title = pathlib.Path(name).stem
            for i in range(scenes):  # the first scene is black, as in a real film
                (landscape(f"{title}{i}") if i else Image.new("RGB", (960, 540))).save(tmp / f"{i:02}.png")
            cover(title, "", 600, 900).save(tmp / "cover.jpg", quality=88)
            out = SD / "films" / name
            attach = ["-attach", tmp / "cover.jpg", "-metadata:s:t", "mimetype=image/jpeg", "-metadata:s:t", "filename=cover.jpg"] if has_cover else []
            run("-framerate", f"1/{SCENE_SEC}", "-i", tmp / "%02d.png", "-f", "lavfi", "-i", "anoisesrc=color=brown:amplitude=0.02",
                "-vf", "fps=24,format=yuv420p", "-c:v", "libx264", "-preset", "slow", "-crf", "26", "-g", "120", "-c:a", "aac", "-b:a", "24k", "-ac", "1",
                "-t", scenes * SCENE_SEC, *attach, out)
            for f in tmp.iterdir():
                f.unlink()
        for name, (artist, seconds) in SONGS.items():
            title = pathlib.Path(name).stem
            picture = []
            if artist:
                cover(title, artist).save(tmp / "c.jpg", quality=88)
                picture = ["-i", tmp / "c.jpg", "-map", "0:a", "-map", "1:v", "-c:v", "copy", "-disposition:v", "attached_pic"]
            run("-f", "lavfi", "-i", "sine=frequency=220:sample_rate=44100", *picture, "-b:a", "16k" if name.endswith("m4a") else "32k", "-ac", "1",
                "-metadata", f"title={title}", "-metadata", f"artist={artist}", "-t", seconds, SD / "music" / name)


if __name__ == "__main__":
    main()
