# intro.film: the short film with the logo of the makers that runs before the title, for AmiTESV, from the player's own
# Data\Video\BGS_Logo.bik. ffmpeg unpacks that one; the Amiga has no player for it.
#   film.py BGS_Logo.bik intro.film
#
# All of it is little-endian. A head of 64 bytes: "OSKF", version 1, the size of the film (2 x 16 bits), the part of it that is
# not always black (x, y, width, height, 16 bits each), pictures, pictures a second as a fraction, samples a second, samples,
# red, green and blue of a grey (128 = as it is). Then the sound, 16 bits, left and right. Then the pictures: a length and that
# many bytes of raw deflate, which are the greys less those of the picture before.
import os, struct, subprocess, sys, zlib

NAME = 'intro.film'
W, FPS, RATE, LONGEST = 960, (24000, 1001), 24000, 30
NO_WINDOW = getattr(subprocess, 'CREATE_NO_WINDOW', 0)


class Stop(Exception):
    pass


def run(ffmpeg, src, *how):
    p = subprocess.run([ffmpeg, '-v', 'error', '-nostdin', '-t', str(LONGEST), '-i', src, *how, '-'], stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, creationflags=NO_WINDOW)
    return p.stdout, p.stderr.decode('utf-8', 'replace').strip()


def size(ffmpeg, src):
    """of the film when it is W wide; ffmpeg says it in the head of a picture"""
    b, e = run(ffmpeg, src, '-map', '0:v:0', '-vf', 'scale=%d:-2' % W, '-frames:v', '1', '-pix_fmt', 'rgb24', '-f', 'image2pipe', '-c:v', 'ppm')
    head = b[:40].split(maxsplit=3)
    if len(head) < 4 or head[0] != b'P6':
        raise Stop(e or 'no picture')
    return int(head[1]), int(head[2])


def less(a, b):
    """a - b, each byte by itself"""
    n = len(a)
    high = int.from_bytes(b'\x80' * n, 'little')
    x, y = int.from_bytes(a, 'little'), int.from_bytes(b, 'little')
    return (((x | high) - (y & ~high)) ^ ((x ^ y ^ high) & high)).to_bytes(n, 'little')


def make(ffmpeg, src, dst):
    """the number of bytes written"""
    w, h = size(ffmpeg, src)
    b, e = run(ffmpeg, src, '-map', '0:v:0', '-vf', 'fps=%d/%d,scale=%d:%d:flags=lanczos' % (FPS + (w, h)), '-pix_fmt', 'rgb24', '-f', 'rawvideo')
    one = w * h * 3
    n = len(b) // one
    if not n:
        raise Stop(e or 'no pictures')
    grey = [b[i * one + 1:(i + 1) * one:3] for i in range(n)]  # the film has hardly any colour: green is the grey
    red, blue = ([b[i * one + c:(i + 1) * one:3] for i in range(0, n, 4)] for c in (0, 2))
    del b
    seen = [y for y in range(h) if any(max(g[y * w:y * w + w]) > 3 for g in grey)]
    if not seen:
        raise Stop('the film is black')
    y0, y1 = max(seen[0] - 2, 0), min(seen[-1] + 3, h)
    band = [g[y0 * w:y1 * w] for g in grey]
    seen = [x for x in range(w) if any(max(g[x::w]) > 3 for g in band)]
    x0 = max(seen[0] - 2, 0) & ~3
    x1 = min((seen[-1] + 6) & ~3, w)
    total = [sum(sum(p[y0 * w:y1 * w]) for p in c) for c in (red, grey[::4], blue)]
    tint = [min(255, round(128 * t / max(total[1], 1))) for t in total]
    sound, _e = run(ffmpeg, src, '-map', '0:a:0', '-ac', '2', '-ar', str(RATE), '-f', 's16le')
    sound = sound[:len(sound) & ~3]
    out, last = [], bytes((x1 - x0) * (y1 - y0))
    for g in band:
        now = b''.join(g[y * w + x0:y * w + x1] for y in range(y1 - y0))
        z = zlib.compressobj(9, zlib.DEFLATED, -15)
        p = z.compress(less(now, last)) + z.flush()
        out += [struct.pack('<I', len(p)), p]
        last = now
    head = b'OSKF' + struct.pack('<I6H5I3B', 1, w, h, x0, y0, x1 - x0, y1 - y0, n, FPS[0], FPS[1], RATE, len(sound) // 4, *tint)
    with open(dst + '.new', 'wb') as f:
        f.write(head.ljust(64, b'\0') + sound + b''.join(out))
    os.replace(dst + '.new', dst)
    return os.path.getsize(dst)


if __name__ == '__main__':
    if len(sys.argv) < 3:
        sys.exit('film.py BGS_Logo.bik intro.film [ffmpeg]')
    try:
        print('%s: %d bytes' % (sys.argv[2], make(sys.argv[3] if len(sys.argv) > 3 else 'ffmpeg', sys.argv[1], sys.argv[2])))
    except (Stop, OSError) as e:
        sys.exit('The film could not be made: %s' % e)
