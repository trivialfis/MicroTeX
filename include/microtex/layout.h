#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace microtex {

struct Metrics {
  float width, height, baseline;  // Logical units, baseline measured from the top.
};

using FontId = std::uint32_t;

struct Font {
  FontId id;  // Index in Engine::fonts(), local to this build.
  std::span<const std::byte> data;
};

struct TextStyle {
  std::string family;  // "serif" or "sans-serif" for shaped text.
  bool bold, italic;
  float size;
};

using TextId = std::uint32_t;

// Called synchronously on the layout thread. Keep native items alongside the
// result, indexed by the returned IDs. Measurement can produce unused items.
struct TextProvider {
  struct Measured {
    TextId index;
    float width, height, baseline;
  };
  // Math glyphs use a unit em; the operation transform supplies the scale.
  virtual TextId glyph(const Font& font, char32_t scalar) = 0;
  virtual Measured text(const TextStyle& style, std::string_view utf8) = 0;
  virtual ~TextProvider() = default;
};

// (x, y) -> (xx*x + xy*y + x0, yx*x + yy*y + y0).
struct Affine {
  float xx = 1, yx = 0, xy = 0, yy = 1, x0 = 0, y0 = 0;
};

struct Text {
  TextId index;
  float x, y;  // Baseline origin.
};

struct Shape {
  enum class Kind { Line, Rectangle, RoundedRectangle } kind;
  bool filled;
  float x, y, width, height;  // Lines end at (x + width, y + height).
  float rx, ry, lineWidth;
  bool round;  // Round caps/joins, otherwise butt/miter.
};

struct Operation {
  Affine transform;
  std::optional<std::uint32_t> ink;  // ARGB, or inherit the host foreground.
  std::variant<Text, Shape> value;
};

class Layout {
 public:
  Metrics metrics() const { return metrics_; }
  std::span<const Operation> operations() const { return operations_; }
  std::size_t storageBytes() const { return operations_.capacity() * sizeof(Operation); }

 private:
  friend class Engine;
  Metrics metrics_;
  std::vector<Operation> operations_;
};

enum class Style { Inline, Display };

struct Options {
  Style style;
  float fontSize;
  std::size_t maxOperations = 10000;
};

class Engine {
 public:
  Engine();
  // Immutable embedded faces, valid for the lifetime of the library.
  static std::span<const Font> fonts();

  // No provider or target is retained. Invalid fragments and provider failures
  // throw; discard that request's native items on failure.
  Layout layout(std::string_view utf8, Options options, TextProvider& provider) const;

};

}  // namespace microtex
