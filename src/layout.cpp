#include <microtex/layout.h>

#include <cmath>
#include <stdexcept>

#include "core/core.h"
#include "core/macro.h"

namespace microtex {
namespace {
struct Builtins {
  Builtins() {
    tex::NewCommandMacro::_init_();
    tex::DefaultTeXFont::_init_();
  }
  ~Builtins() {
    tex::DefaultTeXFont::_free_();
    tex::MacroInfo::_free_();
    tex::NewCommandMacro::_free_();
  }
};
}  // namespace

Engine::Engine() {
  static const Builtins builtins;
}

Layout Engine::layout(std::string_view utf8, Options options, TextProvider& provider) const {
  const float size = options.fontSize;
  if (!std::isfinite(size) || size <= 0) throw std::invalid_argument("Invalid font size");
  tex::Formula formula;
  tex::TeXParser parser(false, tex::utf82wide(utf8), &formula);
  parser.parse();
  const auto style = options.style == Style::Display ? tex::TexStyle::display : tex::TexStyle::text;
  tex::Environment environment(provider, style, std::make_shared<tex::DefaultTeXFont>(size));
  const auto box = formula.createBox(environment);
  Layout result;
  result.metrics_ = {box->_width * size, (box->_height + box->_depth) * size, box->_height * size};
  const auto& m = result.metrics_;
  if (!std::isfinite(m.width) || !std::isfinite(m.height) || !std::isfinite(m.baseline))
    throw std::invalid_argument("Invalid formula dimensions");
  tex::Recorder recorder(result.operations_, provider, options.maxOperations);
  recorder.scale(size, size);
  box->draw(recorder, 0, box->_height);
  return result;
}
}  // namespace microtex
