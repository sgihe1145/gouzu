"""Build the cracked watch icon at native Windows shell sizes using only Python."""
from math import hypot, pi, sin, cos
from pathlib import Path
from struct import pack

def pixel(x, y):
    radius = hypot(x, y)
    if radius > 15.5:
        return 0
    if radius > 14.5:
        return 0xff0a1125
    if radius > 13:
        return 0xffefb461 if x+y<0 else 0xffad6037
    if radius > 12:
        return 0xff482738
    if (0 <= x <= 7 and abs(x+y*2) <= 1) or (-7 <= x <= 0 and abs(x-y) < 1.3) or radius < 1.8:
        return 0xffffe9ae
    if (2 <= y <= 6 and abs(x+y*.5)<.85) or (6 < y <= 8 and abs(x-y+9)<.85) or (y>8 and abs(x+y-7)<.85):
        return 0xff61ebfc
    for i in range(12):
        angle = i*pi/6
        if hypot(x-10.4*cos(angle),y-10.4*sin(angle)) < (1.25 if i%3==0 else .78):
            return 0xffedb775
    return 0xff142643 if x+y<1 else 0xff0f1933

def bitmap(size):
    step = min(32,size)
    coord = [(i*step//size+.5)*32/step-16 for i in range(size)]
    bgra,mask = bytearray(),bytearray()
    for y in reversed(coord):
        row = bytearray((size+31)//32*4)
        for i,x in enumerate(coord):
            color = pixel(x,y)
            bgra.extend(pack('<I', color))
            if not color:
                row[i//8] |= 128 >> (i%8)
        mask.extend(row)
    return pack('<IIIHHIIIIII',40,size,2*size,1,32,0,len(bgra),0,0,0,0)+bgra+mask

sizes = (16,24,32,48,64,128)
offset = 6+16*len(sizes)
entries = bytearray(pack('<HHH',0,1,len(sizes)))
data = bytearray()
for size in sizes:
    image = bitmap(size)
    entries.extend(pack('<BBBBHHII',size,size,0,0,1,32,len(image),offset+len(data)))
    data.extend(image)
Path('watch.ico').write_bytes(entries+data)
Path('watch.rc').write_text('1 ICON "watch.ico"\n')
