# Measure a rendered frame the way a person would judge it: of the pixels that are the thing, how many read as wood,
# how many are washed out, how many are clipped. PNG is decoded here with nothing but zlib, so this runs anywhere.
# Usage: python tools/validation/measure-frame.py <frame.png> [more.png ...]

import sys, zlib, struct

def read_png(path):
    d = open(path, 'rb').read()
    assert d[:8] == b'\x89PNG\r\n\x1a\n'
    pos, idat, w, h, bd, ct = 8, b'', 0, 0, 0, 0
    while pos < len(d):
        ln = struct.unpack('>I', d[pos:pos+4])[0]; typ = d[pos+4:pos+8]; data = d[pos+8:pos+8+ln]
        if typ == b'IHDR': w, h, bd, ct = struct.unpack('>IIBB', data[:10])
        elif typ == b'IDAT': idat += data
        pos += 12 + ln
    raw = zlib.decompress(idat)
    ch = {0: 1, 2: 3, 4: 2, 6: 4}[ct]
    assert bd == 8, bd
    stride = w * ch
    out = bytearray(h * stride)
    prev = bytearray(stride)
    p = 0
    for y in range(h):
        f = raw[p]; p += 1
        line = bytearray(raw[p:p+stride]); p += stride
        if f == 1:
            for i in range(ch, stride): line[i] = (line[i] + line[i-ch]) & 255
        elif f == 2:
            for i in range(stride): line[i] = (line[i] + prev[i]) & 255
        elif f == 3:
            for i in range(stride): line[i] = (line[i] + ((line[i-ch] if i >= ch else 0) + prev[i]) // 2) & 255
        elif f == 4:
            for i in range(stride):
                a = line[i-ch] if i >= ch else 0; b = prev[i]; c = prev[i-ch] if i >= ch else 0
                pa, pb, pc = abs(b-c), abs(a-c), abs(a+b-2*c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[i] = (line[i] + pr) & 255
        out[y*stride:(y+1)*stride] = line
        prev = line
    return w, h, ch, out

for path in sys.argv[1:]:
    w, h, ch, px = read_png(path)
    thing = clipped = wood = washed = 0
    for i in range(0, len(px), ch):
        r, g, b = px[i], px[i+1], px[i+2]
        if max(r, g, b) < 26: continue                 # background
        thing += 1
        if min(r, g, b) >= 250: clipped += 1
        elif r > g > b and (r - b) >= 30: wood += 1
        else: washed += 1
    f = lambda n: round(n / max(thing, 1), 4)
    print(f'{path}: pixels_of_the_thing={thing} clipped={f(clipped)} wood_like={f(wood)} washed={f(washed)}')
