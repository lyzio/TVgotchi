"""Make the character packages (one file each) from the drawing code and the words in firmware/figures/<name>/texts.json.

    python3 firmware/tools/make_figures.py [folder for the files, default firmware/dist/figures]

The format is described in lib/core/package.h. Check the result with test/check_package.cpp.
"""
import json, os, struct, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import spritelib

KEYS = ['fed', 'petted', 'hungry', 'lonely', 'chatter', 'cold', 'warm', 'rain', 'snow', 'moon', 'station']
COUNTS = [6, 6, 4, 4, 8, 2, 2, 2, 2, 4, 2]                 # the same as VOICE_COUNTS in lib/core/voice.h
MAX_LINE, MAX_NAME = 48, 24

def letters(s):
    return len(s)                                           # Python counts letters, not bytes

def build(figure_id, images, preview, texts):
    """texts: {'en': {'name': ..., 'fed': [...], ...}, 'es': ...}"""
    assert len(images) == spritelib.IMAGES
    assert 'en' in texts, 'English is required in every package'
    assert 1 <= len(texts) <= 8
    assert figure_id and len(figure_id) <= 24 and all(c in 'abcdefghijklmnopqrstuvwxyz0123456789-_' for c in figure_id)
    body = bytearray()
    where = {}
    base = 64

    def add(name, data):
        where[name] = base + len(body)
        body.extend(data)

    add('preview', preview)
    image_table_at = base + len(body)
    body.extend(bytes(spritelib.IMAGES * 8))
    language_table_at = base + len(body)
    body.extend(bytes(len(texts) * 12))
    stored = {}                                             # the same picture is stored once
    table = bytearray()
    for i, packed in enumerate(images):
        assert 0 < len(packed) <= 4096, f'picture {i} is {len(packed)} bytes'
        if packed not in stored:
            stored[packed] = base + len(body)
            body.extend(packed)
        table += struct.pack('<II', stored[packed], len(packed))
    languages = bytearray()
    for code, t in texts.items():
        assert 2 <= len(code) <= 3 and code.islower() and code.isalpha(), code
        name = t['name']
        assert 0 < letters(name) <= MAX_NAME, name
        strings = [name]
        for key, count in zip(KEYS, COUNTS):
            assert len(t[key]) == count, f'{figure_id} {code} {key}: {len(t[key])} lines, must be {count}'
            strings += t[key]
        for s in strings:
            assert 0 < letters(s) <= (MAX_NAME if s is name else MAX_LINE), f'{figure_id} {code}: "{s}"'
        words = b''.join(s.encode('utf-8') + b'\0' for s in strings)
        assert len(words) <= 4096, f'{figure_id} {code}: {len(words)} bytes of words'
        languages += struct.pack('<4sII', code.encode(), base + len(body), len(words))
        body.extend(words)
    body[image_table_at - base:image_table_at - base + len(table)] = table
    body[language_table_at - base:language_table_at - base + len(languages)] = languages
    total = 64 + len(body) + 4
    header = bytearray(64)
    header[0:4] = b'TVGP'
    header[4] = 1
    header[5] = len(texts)
    header[6:8] = struct.pack('<H', spritelib.IMAGES)
    header[8:12] = struct.pack('<I', total)
    header[12:16] = struct.pack('<I', where['preview'])
    header[16:20] = struct.pack('<I', len(preview))
    header[20:24] = struct.pack('<I', image_table_at)
    header[24:28] = struct.pack('<I', language_table_at)
    header[28:28 + len(figure_id)] = figure_id.encode()
    data = bytes(header) + bytes(body)
    assert total == len(data) + 4
    assert total <= 160 * 1024, f'{total} bytes is too large'
    return data + struct.pack('<I', zlib.crc32(data) & 0xFFFFFFFF)

def main():
    here = spritelib.HERE
    out_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, '..', 'dist', 'figures')
    os.makedirs(out_dir, exist_ok=True)
    source = os.path.join(here, '..', 'figures')
    made = 0
    for figure_id in sorted(os.listdir(source)):
        path = os.path.join(source, figure_id, 'texts.json')
        if not os.path.exists(path):
            continue
        with open(path, encoding='utf-8') as f:
            texts = json.load(f)
        images, preview = spritelib.draw_character(figure_id)
        data = build(figure_id, images, preview, texts)
        with open(os.path.join(out_dir, figure_id + '.tvg'), 'wb') as f:
            f.write(data)
        with open(os.path.join(out_dir, figure_id + '.bmp'), 'wb') as f:      # shown on the settings page before it is installed
            f.write(preview)
        print(f'{figure_id}.tvg: {len(data)} bytes, languages {", ".join(texts)}')
        made += 1
    assert made, 'no characters found in ' + source

if __name__ == '__main__':
    main()
