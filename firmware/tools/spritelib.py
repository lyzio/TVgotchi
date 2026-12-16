"""What make_sprites.py (the built-in space dog) and make_figures.py (the packages) have in common:
draw a character in every state and store the pictures the way the ESP32 reads them."""
import io, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from PIL import ImageOps
import sprites

def empty_bubble(img, text):
    m, d = sprites.M()
    d.rounded_rectangle((132, 14, 256, 138), 14, fill=255)
    d.polygon([(134, 66), (123, 74), (134, 82)], fill=255)
    sprites.layer(img, m, 255, 2)

sprites._bubble = empty_bubble            # the ESP32 writes the text itself
sprites._centred = lambda *a, **k: None   # and the birthday greeting

STAGES = sprites.STAGES                   # egg, baby, teen, adult
MOODS = ('normal', 'happy', 'hungry', 'sleep')
IMAGES = 42                               # the order is the one in lib/core/package.h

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

def to_packed(image):
    raw = ImageOps.invert(image.convert('L')).convert('1', dither=0).tobytes()   # 1 = black
    assert len(raw) == 264 // 8 * 176
    packed = pack(raw)
    assert unpack(packed) == raw
    return packed, raw

def preview(character):                      # the character on the settings page, as a small BMP file
    img = sprites.render(character, 'adult').convert('L').crop((46, 0, 218, 140)).convert('1', dither=0)
    out = io.BytesIO()
    img.save(out, 'BMP')
    return out.getvalue()

def draw_character(character):
    """The 42 pictures of one character, packed, in the order of lib/core/package.h, and its preview."""
    images = []
    for s in STAGES:                                                         # 0-31: stage, mood, talking
        for m in MOODS:
            for talk in (False, True):
                images.append(to_packed(sprites.render(character, s, m, 0, 'x' if talk else None)))
    images.append(to_packed(sprites.birthday_screen(character, 'en', '', 0)))      # 32
    welcome = to_packed(sprites.welcome_screen(character, 'en', '', False))
    # The welcome picture has no words in it, so it is the same in every language. Make sure it stays so.
    assert welcome[1] == to_packed(sprites.welcome_screen(character, 'es', '', False))[1], 'the welcome picture depends on the language'
    images.append(welcome)                                                    # 33
    for s in STAGES:                                                         # 34-41: the hop after food or a cuddle
        for f in (1, 2):
            images.append(to_packed(sprites.render(character, s, 'happy', f, 'x')))
    assert len(images) == IMAGES
    return [p for p, _ in images], preview(character)
