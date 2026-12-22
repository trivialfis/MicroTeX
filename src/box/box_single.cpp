#include "box_single.h"
#include "fonts/fonts.h"

using namespace std;
using namespace tex;

CharBox::CharBox(const Char& c) {
  _cf = c.getCharFont();
  _size = c.getSize();
  _width = c.getWidth();
  _height = c.getHeight();
  _depth = c.getDepth();
  _italic = c.getItalic();
}

void CharBox::addItalicCorrectionToWidth() {
  _width += _italic;
  _italic = 0;
}

void CharBox::draw(Recorder& g2, float x, float y) {
  g2.translate(x, y);
  if (_size != 1) g2.scale(_size, _size);
  g2.glyph(_cf->fontId, _cf->chr);
  // reset
  if (_size != 1) g2.scale(1.f / _size, 1.f / _size);
  g2.translate(-x, -y);
}

int CharBox::lastFontId() {
  return _cf->fontId;
}

TextRenderingBox::TextRenderingBox(microtex::TextProvider::Measured measured, float scale)
    : _id(measured.index), _scale(scale) {
  _height = measured.baseline * scale;
  _depth = measured.height * scale - _height;
  _width = (measured.width + 0.4f) * scale;
}

void TextRenderingBox::draw(Recorder& g2, float x, float y) {
  g2.translate(x, y);
  g2.scale(_scale, _scale);
  g2.text(_id);
  g2.scale(1 / _scale, 1 / _scale);
  g2.translate(-x, -y);
}

LineBox::LineBox(const vector<float>& lines, float thickness) {
  _thickness = thickness;
  if (lines.size() % 4 != 0) throw ex_invalid_param("The vector not represent lines.");
  _lines = lines;
}

void LineBox::draw(Recorder& g2, float x, float y) {
  const float oldThickness = g2.getStroke().lineWidth;
  g2.setStrokeWidth(_thickness);
  g2.translate(0, -_height);
  int count = _lines.size() / 4;
  for (int i = 0; i < count; i++) {
    int j = i * 4;
    float x1 = _lines[j] + x, y1 = _lines[j + 1] + y;
    float x2 = _lines[j + 2] + x, y2 = _lines[j + 3] + y;
    g2.drawLine(x1, y1, x2, y2);
  }
  g2.translate(0, _height);
  g2.setStrokeWidth(oldThickness);
}

RuleBox::RuleBox(float thickness, float width, float shift, color c, bool trueshift)
  : _color(c), _speShift(0) {
  _height = thickness;
  _width = width;
  if (trueshift) {
    _shift = shift;
  } else {
    _shift = 0;
    _speShift = shift;
  }
}

void RuleBox::draw(Recorder& g2, float x, float y) {
  const color oldColor = g2.getColor();
  if (!isTransparent(_color)) g2.setColor(_color);
  const Stroke& oldStroke = g2.getStroke();
  g2.setStroke(Stroke(_height, CAP_BUTT, JOIN_BEVEL));
  y = y - _height / 2.f - _speShift;
  g2.drawLine(x, y, x + _width, y);
  g2.setStroke(oldStroke);
  g2.setColor(oldColor);
}
