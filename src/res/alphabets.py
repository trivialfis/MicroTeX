"""Generate MicroTeX's Greek and Cyrillic layout tables at build time.

CMake runs ``alphabets.py <res> <alphabets.cpp>``. Each language's XML
manifest lists the font metrics, symbol definitions and Unicode mappings to
compile. The generated C++ registers them alongside the built-in TeX tables,
so layout needs neither an XML parser nor the source XML files at runtime.

These tables describe glyph selection and spacing, not glyph outlines.
The corresponding TrueType data comes from ``embed_fonts.py``.
"""

import json
from pathlib import Path
import sys
import xml.etree.ElementTree as ET


def table(kind, rows):
    if rows:
        yield kind + "_START"
        for row in sorted(rows):
            yield ", ".join(map(str, row)) + ","
        yield kind + "_END"


def font_data(directory, font):
    yield f"DEF_FONT({font.attrib['id']}, {directory}/{font.attrib['name']}, 0)"
    for key in ("space", "xHeight", "quad"):
        yield f"{key}({font.attrib[key]})"
    for style in ("bold", "roman", "it", "ss", "tt"):
        version = font.get(style + "Version")
        if version:
            yield f"{style}({version})"
    metrics, kerns, ligatures = [], [], []
    for char in font.findall("Char"):
        code = int(char.attrib["code"])
        metrics.append((code, char.get("width"), char.get("height"),
                        char.get("depth", 0), char.get("italic", 0)))
        for kern in char.findall("Kern"):
            kerns.append((code, int(kern.attrib["code"]), kern.attrib["val"]))
        for lig in char.findall("Lig"):
            ligatures.append((code, int(lig.attrib["code"]), lig.attrib["ligCode"]))
    yield from table("METRICS", metrics)
    yield from table("KERNS", kerns)
    yield from table("LIGTURES", ligatures)
    yield "END"


def generate(root):
    yield '#include "fonts/fonts.h"'
    yield '#include "res/font_def.res.h"'
    yield "using namespace tex;"
    fonts, glyphs, mappings = [], [], []
    for name in ("greek", "cyrillic"):
        directory = root / name
        language = ET.parse(directory / f"language_{name}.xml")

        def read(element):
            return ET.parse(directory / element.attrib["include"]).getroot()

        for element in language.findall("FontDescriptions/Metrics"):
            font = read(element)
            fonts.append(font.attrib["id"])
            yield from font_data(name, font)
        for glyph in read(language.find("SymbolMappings/Mapping")):
            key = json.dumps(glyph.attrib["name"])
            glyphs.append(f'{{FontInfo::__id("{glyph.attrib["fontId"]}"), {glyph.attrib["ch"]}, {key}}},')
        for symbol in read(language.find("TeXSymbols")):
            key = json.dumps(symbol.attrib["name"])
            kind = {"ord": "ordinary", "acc": "accent"}[symbol.attrib["type"]]
            mappings.append(f"SymbolAtom::addSymbolAtom(sptrOf<SymbolAtom>({key}, AtomType::{kind}, false));")
        for item in read(language.find("FormulaSettings")).iter("Map"):
            field = "symbol" if "symbol" in item.attrib else "formula"
            target = "_symbolMappings" if field == "symbol" else "_symbolFormulaMappings"
            mappings.append(f'Formula::{target}.try_emplace({ord(item.attrib["char"])}, {json.dumps(item.attrib[field])});')

    yield "void tex::DefaultTeXFont::registerAlphabets() {"
    for font in fonts:
        yield f'FontInfo::__predefine_name("{font}");'
    for font in fonts:
        yield f"__font_reg({font})();"
    yield "const __symbol_component glyphs[] = {"
    yield from glyphs
    yield "};"
    yield "__push_symbols(glyphs, __len(glyphs));"
    yield from mappings
    yield "}"


if __name__ == "__main__":
    Path(sys.argv[2]).write_text("\n".join(generate(Path(sys.argv[1]))) + "\n", encoding="utf-8")
