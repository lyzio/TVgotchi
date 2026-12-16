"""Draw the built-in character, the space dog (sprites.py), and store it in the program for the ESP32.
The other characters are packages: see make_figures.py.

    python3 firmware/tools/make_sprites.py        (needs Pillow and the DejaVu fonts)
"""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import spritelib

BUILT_IN = 'dog'
images, preview = spritelib.draw_character(BUILT_IN)

blobs, names, order = [], {}, []
for packed in images:
    if packed not in names:
        names[packed] = f'IMG{len(blobs)}'
        blobs.append(packed)
    order.append(names[packed])

with open(os.path.join(spritelib.HERE, '..', 'src', 'sprites_data.h'), 'w') as f:
    f.write('// Made by tools/make_sprites.py. Do not edit.\n#pragma once\n#include <Arduino.h>\n\n'
            'struct Image { const uint8_t *data; uint16_t size; };\n')
    for i, b in enumerate(blobs):
        f.write(f'static const uint8_t IMG{i}[] PROGMEM = {{{",".join(map(str, b))}}};\n')
    # the 42 pictures in the order of lib/core/package.h: pet [stage][mood][talking], birthday, welcome, move [stage][step]
    f.write('static const Image DOG[] = {' + ','.join(f'{{{x},sizeof {x}}}' for x in order) + '};\n')
    f.write(f'static const uint8_t DOG_PREVIEW[] PROGMEM = {{{",".join(map(str, preview))}}};\n')
print(len(blobs), 'pictures,', sum(map(len, blobs)) // 1024, 'kB, preview', len(preview), 'bytes')
