"""Generate the grayscale glyph atlas and the Android launcher icon."""
from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
import math
import sys
import zlib

atlas = Image.new("L", (1024, 512))
draw = ImageDraw.Draw(atlas)
font = ImageFont.truetype("assets/Manrope.ttf", 44)
font.set_variation_by_axes([650])
widths = []
for i in range(128):
    text = chr(i + 32) if i < 95 else "áéíóúñÁÉÍÓÚÑ·"[i-95:i-94]
    x, y = 64 * (i % 16), 64 * (i // 16)
    draw.text((x + 6, y + 47), text, font=font, fill=255, anchor="ls")
    widths.append(round(font.getlength(text), 2))

def logo(d, x, y, scale, color):
    for i in range(4):
        w = 26 - 2*i
        pts = [(x+scale*u, y+scale*v) for u, v in
               [(32-w, 17+10*i), (32, 6+10*i), (32+w, 17+10*i), (32, 28+10*i), (32-w, 17+10*i)]]
        d.line(pts, fill=color, width=4*scale, joint="curve")

logo(draw, 0, 448, 1, 255)
# One cell per tool. Paths live in the same 64 pixel grid as the glyphs.
for i in range(6):
    def line(*coords):
        draw.line([(64*(i+1)+x, 448+y) for x,y in coords], fill=255, width=4, joint="curve")
    if i in (0,1):
        s = 1 if i == 0 else -1
        line(*[(x, 36-s*18*math.exp(-((x-32)/12)**2)) for x in range(6,59)])
        y = 46 if i == 0 else 18
        line((24,y),(40,y))
        if i == 0:
            line((32,y-8),(32,y+8))
    elif i == 2:
        for j in (18,32,46):
            line(*[(x,j+4*math.sin(x/7)) for x in range(6,59)])
    elif i == 3:
        line((6,45),(19,28),(45,28),(58,45))
        line((14,17),(50,17))
    elif i == 4:
        for j in range(4):
            a = math.pi*j/2
            def rot(u,v):
                return (32+u*math.cos(a)-v*math.sin(a),32+u*math.sin(a)+v*math.cos(a))
            line(rot(0,0),rot(24,0))
            line(rot(15,-9),rot(24,0),rot(15,9))
    else:
        for s in (-1,1):
            line((32+24*s,32),(32+7*s,32))
            line((32+16*s,23),(32+7*s,32),(32+16*s,41))
        line((32,9),(32,55))

data = zlib.compress(atlas.tobytes(), 9)
Path("build/atlas.hpp").write_text(
    "constexpr float advances[] = {" + ",".join(map(str,widths)) + "};\n"
    "constexpr unsigned char compressed[] = {\n" +
    "\n".join(",".join(map(str,data[j:j+32]))+"," for j in range(0,len(data),32)) + "};\n")
if '--icon' not in sys.argv:
    sys.exit(0)
icon = Image.new("RGB",(1024,1024),"#14242c")
logo(ImageDraw.Draw(icon),128,128,12,"#78e5c2")
icon.resize((432,432),Image.Resampling.LANCZOS).save("android/res/drawable-nodpi/icon.png")
