"""Draw the characters (sprites.py) and store them for the ESP32.

    python3 firmware/tools/make_sprites.py        (needs Pillow and the DejaVu fonts)
"""
import io, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from PIL import ImageDraw, ImageOps
import sprites

def empty_bubble(img, text):
    m, d = sprites.M()
    d.rounded_rectangle((132, 14, 256, 138), 14, fill=255)
    d.polygon([(134, 66), (123, 74), (134, 82)], fill=255)
    sprites.layer(img, m, 255, 2)

sprites._bubble = empty_bubble            # the ESP32 writes the text itself
sprites._centred = lambda *a, **k: None   # and the birthday greeting

def pack(data):
    """PackBits: n<128: n+1 bytes as they are. n>128: the next byte 257-n times."""
    out, i = bytearray(), 0
    while i < len(data):
        run = 1
        while i + run < len(data) and run < 128 and data[i + run] == data[i]:
            run += 1
        if run > 2:
            out += bytes((257 - run, data[i])); i += run
            continue
        j = i
        while j < len(data) and j - i < 128 and not (j + 2 < len(data) and data[j] == data[j + 1] == data[j + 2]):
            j += 1
        out.append(j - i - 1); out += data[i:j]; i = j
    return bytes(out)

def unpack(data):
    out, i = bytearray(), 0
    while i < len(data):
        n = data[i]; i += 1
        if n < 128:
            out += data[i:i + n + 1]; i += n + 1
        else:
            out += bytes((data[i],)) * (257 - n); i += 1
    return bytes(out)

blobs, names = [], {}

def add(image):
    raw = ImageOps.invert(image.convert('L')).convert('1', dither=0).tobytes()   # 1 = black
    assert len(raw) == 264 // 8 * 176
    packed = pack(raw)
    assert unpack(packed) == raw
    if packed not in names:
        names[packed] = f'IMG{len(blobs)}'
        blobs.append(packed)
    return names[packed]

chars, stages, moods = sprites.CHARACTERS, sprites.STAGES, ('normal', 'happy', 'hungry', 'sleep')
pet = [add(sprites.render(c, s, m, 0, 'x' if talk else None))
       for c in chars for s in stages for m in moods for talk in (False, True)]
birthday = [add(sprites.birthday_screen(c, 'en', '', 0)) for c in chars]
welcome = [add(sprites.welcome_screen(c, lang, '', False)) for c in chars for lang in ('en', 'es')]
# the two other steps of the little hop after food or a cuddle
move = [add(sprites.render(c, s, 'happy', f, 'x')) for c in chars for s in stages for f in (1, 2)]

def preview(character):                      # the figure on the settings page, as a small BMP file
    img = sprites.render(character, 'adult').convert('L').crop((46, 0, 218, 140)).convert('1', dither=0)
    out = io.BytesIO()
    img.save(out, 'BMP')
    return out.getvalue()
previews = [preview(c) for c in chars]

with open(os.path.join(HERE, '..', 'src', 'sprites_data.h'), 'w') as f:
    f.write('// Made by tools/make_sprites.py. Do not edit.\n#pragma once\n#include <Arduino.h>\n\n'
            'struct Image { const uint8_t *data; uint16_t size; };\n')
    for i, b in enumerate(blobs):
        f.write(f'static const uint8_t IMG{i}[] PROGMEM = {{{",".join(map(str, b))}}};\n')
    table = lambda name, items: f.write(f'static const Image {name}[] = {{'
                                        + ','.join(f'{{{x},sizeof {x}}}' for x in items) + '};\n')
    table('PET', pet)              # [character][stage][mood][talking]
    table('BIRTHDAY', birthday)    # [character]
    table('WELCOME', welcome)      # [character][language]
    table('MOVE', move)            # [character][stage][step]
    for i, b in enumerate(previews):
        f.write(f'static const uint8_t PREVIEW{i}[] PROGMEM = {{{",".join(map(str, b))}}};\n')
    table('PREVIEW', [f'PREVIEW{i}' for i in range(len(previews))])
print(len(blobs), 'pictures,', sum(map(len, blobs)) // 1024, 'kB')
