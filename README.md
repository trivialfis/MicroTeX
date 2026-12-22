# MicroTeX

MicroTeX typesets UTF-8 LaTeX fragments into metrics and an ordered display list.
It does not open a window, select a graphics backend, or rasterize text.

This is the Tex engine extracted from the [MicroTeX](https://github.com/NanoMichael/MicroTeX) project.

## Building

Use CMake 3.25+, a C++20 compiler, and Python 3 (standard library only).
At build time, `src/res/alphabets.py` compiles the Greek and Cyrillic layout
tables and `src/res/embed_fonts.py` embeds the TrueType faces. No graphics
or XML library is needed.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

For embedding, use `add_subdirectory` or `FetchContent` and link `MicroTeX::Core`.
Distribute the generated `MicroTeXNotices.txt` with the application. No separate
font files, XML files, or system font installation are required for math glyphs.

## Layout and painting

```cpp
#include <microtex/layout.h>

microtex::Engine engine;
auto layout = engine.layout(R"(\frac{x}{2} + \Text{hello})",
                            {microtex::Style::Inline, 16.f}, provider);
auto metrics = layout.metrics();
for (const auto& op : layout.operations()) {
  paint(op);  // Client code
}
```

Each call has its own parser and box tree. Calls can run concurrently with separate
providers. The engine invokes the provider synchronously, never during painting:

- `glyph(font, scalar)` resolves a character in the embedded face `font.data`.
  Cache native faces by `font.id`, an index into `Engine::fonts()` valid for
  this build. The bytes live as long as the library. TeX supplies the metrics;
  use a unit em and return an ID for the native glyph.
- `text(style, utf8)` shapes a run in the requested system family and style. Return an
  ID plus the logical width, height, and baseline at the requested font size.

Keep the native items with their layout. Text IDs are local to the provider and
need not correspond to operation order. Callbacks may throw; discard the
request's items if layout fails. Document-level definitions are not supported.

Metrics are in logical units, measured from the top left. Paint in order,
applying each operation's transform independently relative to the layout
origin. Text positions are baseline origins. The transform already includes
font scaling. An absent ink inherits the client's foreground; explicit colors
are ARGB. Changing the inherited foreground requires only repainting.

## License

This fork of Nano Michael's MicroTeX is distributed under the [MIT license](LICENSE).
Fonts and their metrics have separate terms under `res/fonts/licences`,
`res/greek` and `res/cyrillic`.