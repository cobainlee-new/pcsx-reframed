#!/usr/bin/env python3
"""The sample overlays (frontend/ab/overlays/*.png), drawn here so they are nobody else's art.

  python tools/make_overlays.py [OUT_DIR]

1280x720 RGBA. "Dark frame" fills the bands at the sides of a 4:3 picture (it is 960 wide at 720p: x 160 to
1120) and rounds its corners; "Vignette" darkens the screen's edges and suits 4:3 and 16:9. Standard library only.
"""
import os
import struct
import sys
import zlib

W, H = 1280, 720


def png(path, pixel):
    raw = b''.join(b'\0' + b''.join(bytes(pixel(x, y)) for x in range(W)) for y in range(H))

    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))

    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', W, H, 8, 6, 0, 0, 0))
                + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def frame(x, y):
    """the distance to a 960x720 rectangle with 28 px corners: outside it the frame, its rim lighter"""
    r = 28
    dx, dy = abs(x + .5 - W / 2) - (480 - r), abs(y + .5 - H / 2) - (360 - r)
    d = (max(dx, 0) ** 2 + max(dy, 0) ** 2) ** .5 + min(max(dx, dy), 0) - r
    a = min(max(d + .5, 0), 1)
    if a == 0:
        return 0, 0, 0, 0
    shade = 58 - 34 * min(d / 14, 1) if d < 14 else 24 - 10 * (d - 14) / 146
    shade = max(int(shade), 10)
    return shade, shade + 2, shade + 6, int(a * 255 + .5)


def vignette(x, y):
    u, v = (x + .5) / W * 2 - 1, (y + .5) / H * 2 - 1
    e = max((u ** 4 + v ** 4) ** .5 - .45, 0) / .97
    return 0, 0, 0, int(min(e, 1) ** 1.5 * 230)


if __name__ == '__main__':
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', 'frontend', 'ab', 'overlays')
    os.makedirs(out, exist_ok=True)
    png(os.path.join(out, 'Dark frame.png'), frame)
    png(os.path.join(out, 'Vignette.png'), vignette)
