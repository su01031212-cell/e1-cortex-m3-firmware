#!/usr/bin/env python3
"""Build docs/demo.gif: a terminal-style replay of the real UART log.

The text comes from artifacts/uart.txt (captured from an actual QEMU run);
only the typing/reveal animation is synthetic.
"""
import os

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOG = os.path.join(ROOT, "artifacts", "uart.txt")
OUT = os.path.join(ROOT, "docs", "demo.gif")

W, H, BAR = 860, 840, 36
BG = (13, 17, 23)
BARBG = (22, 27, 34)
FG = (201, 209, 217)
PROMPT = (126, 231, 135)
BLUE = (88, 166, 255)
PURPLE = (210, 168, 255)
GOLD = (255, 199, 95)
DIM = (139, 148, 158)

font = ImageFont.truetype(r"C:\Windows\Fonts\consola.ttf", 13)
small = ImageFont.truetype(r"C:\Windows\Fonts\consola.ttf", 11)

with open(LOG, encoding="utf-8") as f:
    lines = f.read().replace("\r\n", "\n").split("\n")
while lines and lines[-1] == "":
    lines.pop()


def frame(n_lines, cmd):
    img = Image.new("RGB", (W, H), BG)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, W, BAR], fill=BARBG)
    d.ellipse([14, 12, 25, 23], fill=(255, 95, 86))
    d.ellipse([33, 12, 44, 23], fill=(255, 189, 46))
    d.ellipse([52, 12, 63, 23], fill=(39, 201, 63))
    d.text((80, 10), "qemu-system-arm -M mps2-an385 -cpu cortex-m3", font=small, fill=DIM)

    y = BAR + 12
    d.text((16, y), "$ " + cmd, font=font, fill=PROMPT)
    y += 18
    for i in range(n_lines):
        t = lines[i]
        color = FG
        if t.startswith("[probe"):
            color = BLUE
        elif "verdict" in t:
            color = PURPLE
        elif "FINAL" in t or "votes for" in t:
            color = GOLD
        d.text((16, y), t, font=font, fill=color)
        y += 17
    if n_lines == len(lines):
        d.rectangle([16, y + 1, 24, y + 15], fill=FG)
    return img


frames = []
cmd = "make run"
for i in range(1, len(cmd) + 1):
    frames.append(frame(0, cmd[:i]))
frames.append(frame(0, cmd))
frames.append(frame(0, cmd))

for n in range(1, len(lines) + 1):
    frames.append(frame(n, cmd))
    if n in (8, 15, 22, 30, 38):
        frames.append(frame(n, cmd))

last = frame(len(lines), cmd)
frames.extend([last] * 14)

frames[0].save(
    OUT,
    save_all=True,
    append_images=frames[1:],
    duration=80,
    loop=0,
    optimize=True,
)
print("wrote", OUT, os.path.getsize(OUT), "bytes,", len(frames), "frames")
