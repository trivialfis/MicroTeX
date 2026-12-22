"""Generate MicroTeX's read-only TrueType font catalog at build time.

CMake runs ``embed_fonts.py <res> <embedded_fonts.cpp> <ttf>...``. Each
input becomes one byte array in the library. Its path relative to ``res``
links TeX metric tables to that array, so tables sharing a face also share
its bytes and font ID. IDs are catalog indices, not persistent identifiers.

Clients use ``Engine::fonts()`` or the glyph callback to obtain the bytes
and create native font faces without installing or locating font files.
"""

import json
from pathlib import Path
import sys


def generate(root, files):
    yield '#include "fonts/font_info.h"'
    yield '#include <stdexcept>'
    yield 'std::span<const microtex::Font> microtex::Engine::fonts() {'
    for index, path in enumerate(files):
        yield f'alignas(4) static const unsigned char face{index}[] = {{'
        data = path.read_bytes()
        for start in range(0, len(data), 32):
            yield ",".join(map(str, data[start:start + 32])) + ","
        yield '};'
    yield 'static const microtex::Font faces[] = {'
    for index in range(len(files)):
        yield f'{{{index}, std::as_bytes(std::span(face{index}))}},'
    yield '};'
    yield 'return faces;'
    yield '}'
    yield 'const microtex::Font& tex::FontInfo::embeddedFont(std::string_view resource) {'
    for index, path in enumerate(files):
        key = json.dumps(path.relative_to(root).as_posix())
        yield f'if (resource == {key}) return microtex::Engine::fonts()[{index}];'
    yield 'throw std::logic_error("Missing embedded font: " + std::string(resource));'
    yield '}'


if __name__ == "__main__":
    root, output, *files = map(Path, sys.argv[1:])
    output.write_text("\n".join(generate(root, files)) + "\n", encoding="utf-8")
