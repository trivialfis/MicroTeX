#include "core/core.h"

#include "atom/atom_basic.h"
#include "box/box_group.h"
#include "common.h"

using namespace std;
using namespace tex;

#ifdef HAVE_LOG

void print_box(const sptr<Box>& b, int dep, vector<bool>& lines) {
  __print("%-4d", dep);
  if (lines.size() < dep + 1) lines.resize(dep + 1, false);

  for (int i = 0; i < dep - 1; i++) {
    if (lines[i]) {
      __print("    ");
    } else {
      __print(" │  ");
    }
  }

  if (dep > 0) {
    if (lines[dep - 1]) {
      __print(" └──");
    } else {
      __print(" ├──");
    }
  }

  if (b == nullptr) {
    __print(ANSI_COLOR_RED " NULL\n");
    return;
  }

  const vector<sptr<Box>>& children = b->descendants();
  const size_t c = children.size();
  const string& str = demangle_name(typeid(*(b)).name());
  string name = str.substr(str.find_last_of("::") + 1);
  if (c > 0) {
    __print(ANSI_COLOR_CYAN " %s\n" ANSI_RESET, name.c_str());
  } else {
    __print(" %s\n", name.c_str());
  }

  for (size_t i = 0; i < c; i++) {
    lines[dep] = i == c - 1;
    print_box(children[i], dep + 1, lines);
  }
}

void tex::print_box(const sptr<Box>& b) {
  vector<bool> lines;
  ::print_box(b, 0, lines);
  __print("\n");
}

#endif  // HAVE_LOG

float Environment::getInterline() const {
  return _interline * SpaceAtom::getFactor(_interlineUnit, *this);
}

void Environment::setTextWidth(UnitType wu, float w) {
  _textWidth = w * SpaceAtom::getFactor(wu, *this);
}

sptr<Environment>& Environment::copy() {
  Environment* t = new Environment(*_provider, _style, _scaleFactor, _tf, _textStyle, _smallCap);
  _copy = sptr<Environment>(t);
  return _copy;
}

sptr<Environment>& Environment::copy(const sptr<TeXFont>& tf) {
  Environment* te = new Environment(*_provider, _style, _scaleFactor, tf, _textStyle, _smallCap);
  te->_textWidth = _textWidth;
  te->_interline = _interline;
  te->_interlineUnit = _interlineUnit;
  _copytf = sptr<Environment>(te);
  return _copytf;
}

sptr<Environment>& Environment::crampStyle() {
  Environment* t = new Environment(*_provider, _style, _scaleFactor, _tf, _textStyle, _smallCap);
  _cramp = sptr<Environment>(t);
  const i8 style = static_cast<i8>(_style);
  _cramp->_style = static_cast<TexStyle>(style % 2 == 1 ? style : style + 1);
  return _cramp;
}

sptr<Environment>& Environment::dnomStyle() {
  Environment* t = new Environment(*_provider, _style, _scaleFactor, _tf, _textStyle, _smallCap);
  _dnom = sptr<Environment>(t);
  const i8 style = static_cast<i8>(_style);
  _dnom->_style = static_cast<TexStyle>(2 * (style / 2) + 1 + 2 - 2 * (style / 6));
  return _dnom;
}

sptr<Environment>& Environment::numStyle() {
  Environment* t = new Environment(*_provider, _style, _scaleFactor, _tf, _textStyle, _smallCap);
  _num = sptr<Environment>(t);
  const i8 style = static_cast<i8>(_style);
  _num->_style = static_cast<TexStyle>(style + 2 - 2 * (style / 6));
  return _num;
}

sptr<Environment>& Environment::rootStyle() {
  Environment* t = new Environment(*_provider, _style, _scaleFactor, _tf, _textStyle, _smallCap);
  _root = sptr<Environment>(t);
  _root->_style = TexStyle::scriptScript;
  return _root;
}

sptr<Environment>& Environment::subStyle() {
  Environment* t = new Environment(*_provider, _style, _scaleFactor, _tf, _textStyle, _smallCap);
  _sub = sptr<Environment>(t);
  const i8 style = static_cast<i8>(_style);
  _sub->_style = static_cast<TexStyle>(2 * (style / 4) + 4 + 1);
  return _sub;
}

sptr<Environment>& Environment::supStyle() {
  Environment* t = new Environment(*_provider, _style, _scaleFactor, _tf, _textStyle, _smallCap);
  _sup = sptr<Environment>(t);
  const i8 style = static_cast<i8>(_style);
  _sup->_style = static_cast<TexStyle>(2 * (style / 4) + 4 + (style % 2));
  return _sup;
}
