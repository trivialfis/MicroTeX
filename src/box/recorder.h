#pragma once

#include <microtex/layout.h>
#include "graphic/graphic_basic.h"

namespace tex {

enum TypefaceStyle { PLAIN = 0, BOLD = 1, ITALIC = 2 };

class Recorder {
  std::vector<microtex::Operation>& operations;
  microtex::TextProvider& provider;
  std::size_t limit;
  microtex::Affine matrix;
  color ink = transparent;
  Stroke stroke;

  void record(std::variant<microtex::Text, microtex::Shape> value);
  void shape(microtex::Shape::Kind kind, bool filled, float x, float y,
             float w, float h, float rx = 0, float ry = 0);

 public:
  Recorder(std::vector<microtex::Operation>& output, microtex::TextProvider& provider,
           std::size_t limit)
      : operations(output), provider(provider), limit(limit) {}

  void setColor(color value) { ink = value; }
  color getColor() const { return ink; }
  void setStroke(Stroke value) { stroke = value; }
  Stroke getStroke() const { return stroke; }
  void setStrokeWidth(float value) { stroke.lineWidth = value; }
  void translate(float x, float y);
  void scale(float x, float y);
  void rotate(float angle, float x, float y);
  float sx() const { return std::hypot(matrix.xx, matrix.yx); }
  void glyph(int font, char32_t scalar);
  void text(microtex::TextId id) { record(microtex::Text{id, 0, 0}); }
  void drawLine(float x, float y, float x2, float y2);
  void drawRect(float x, float y, float w, float h);
  void fillRect(float x, float y, float w, float h);
  void drawRoundRect(float x, float y, float w, float h, float rx, float ry);
};

}  // namespace tex
