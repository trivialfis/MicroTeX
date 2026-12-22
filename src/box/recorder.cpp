#include "box/recorder.h"
#include "fonts/font_info.h"

#include <stdexcept>

namespace tex {
using microtex::Shape;

void Recorder::record(std::variant<microtex::Text, Shape> value) {
  if (operations.size() >= limit) throw std::length_error("Formula operation limit exceeded");
  operations.push_back({matrix, isTransparent(ink) ? std::nullopt : std::optional(ink), value});
}

void Recorder::shape(Shape::Kind kind, bool filled, float x, float y,
                     float w, float h, float rx, float ry) {
  record(Shape{kind, filled, x, y, w, h, rx, ry, stroke.lineWidth, stroke.cap == CAP_ROUND});
}

void Recorder::translate(float x, float y) {
  matrix.x0 += matrix.xx * x + matrix.xy * y;
  matrix.y0 += matrix.yx * x + matrix.yy * y;
}

void Recorder::scale(float x, float y) {
  matrix.xx *= x;
  matrix.yx *= x;
  matrix.xy *= y;
  matrix.yy *= y;
}

void Recorder::rotate(float angle, float x, float y) {
  translate(x, y);
  const float c = std::cos(angle), s = std::sin(angle);
  const auto m = matrix;
  matrix = {m.xx * c + m.xy * s, m.yx * c + m.yy * s,
            m.xy * c - m.xx * s, m.yy * c - m.yx * s, m.x0, m.y0};
  translate(-x, -y);
}

void Recorder::glyph(int font, char32_t scalar) {
  text(provider.glyph(FontInfo::__get(font)->font(), scalar));
}

void Recorder::drawLine(float x, float y, float x2, float y2) {
  shape(Shape::Kind::Line, false, x, y, x2 - x, y2 - y);
}

void Recorder::drawRect(float x, float y, float w, float h) {
  shape(Shape::Kind::Rectangle, false, x, y, w, h);
}

void Recorder::fillRect(float x, float y, float w, float h) {
  shape(Shape::Kind::Rectangle, true, x, y, w, h);
}

void Recorder::drawRoundRect(float x, float y, float w, float h, float rx, float ry) {
  shape(Shape::Kind::RoundedRectangle, false, x, y, w, h, rx, ry);
}

}  // namespace tex
