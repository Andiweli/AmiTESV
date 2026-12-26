# Makes the picture that the Amiga shows while the game loads: python3 startbild.py picture.png Startbild.rgb [854x480]
# No larger than the screen, its shape kept; see-through parts become black, as the screen around it.
import struct
import sys
from PIL import Image

w, h = map(int, (sys.argv[3] if len(sys.argv) > 3 else '854x480').split('x'))
im = Image.open(sys.argv[1]).convert('RGBA')
if im.width > w or im.height > h:
    im.thumbnail((w, h), Image.LANCZOS)
out = Image.new('RGBA', im.size, (0, 0, 0, 255))
out.alpha_composite(im)
with open(sys.argv[2], 'wb') as f:
    f.write(b'ABLD' + struct.pack('>HH', *im.size) + out.convert('RGB').tobytes())
print('%dx%d' % im.size)
