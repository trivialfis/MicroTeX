#include "fonts/fonts.h"

#include <cmath>

#include "common.h"
#include "fonts/symbol_reg.h"
#include "box/recorder.h"

using namespace std;
using namespace tex;

const int TeXFont::NO_FONT = -1;

string* DefaultTeXFont::_defaultTextStyleMappings;
map<string, vector<CharFont*>> DefaultTeXFont::_textStyleMappings;
map<string, CharFont> DefaultTeXFont::_symbolMappings;
map<string, float> DefaultTeXFont::_generalSettings;
/** no extension part for that kind (TOP, MID, REP or BOT) */
const int DefaultTeXFont::NONE = -1;
/** font type */
const int DefaultTeXFont::NUMBERS = 0;
const int DefaultTeXFont::CAPITAL = 1;
const int DefaultTeXFont::SMALL = 2;
const int DefaultTeXFont::IS_UNICODE = 3;
/** font information */
const int DefaultTeXFont::WIDTH = 0;
const int DefaultTeXFont::HEIGHT = 1;
const int DefaultTeXFont::DEPTH = 2;
const int DefaultTeXFont::IT = 3;
/** extensions */
const int DefaultTeXFont::TOP = 0;
const int DefaultTeXFont::MID = 1;
const int DefaultTeXFont::REP = 2;
const int DefaultTeXFont::BOT = 3;

TeXFont::~TeXFont() {}

DefaultTeXFont::~DefaultTeXFont() {
#ifdef HAVE_LOG
  __dbg("DefaultTeXFont destruct\n");
#endif  // HAVE_LOG
}

void DefaultTeXFont::__register_symbols_set(const SymbolsSet& set) {
  for (auto reg : set.regs()) reg();
}

void DefaultTeXFont::__push_symbols(const __symbol_component* symbols, const int len) {
  for (int i = 0; i < len; i++) {
    const __symbol_component& c = symbols[i];
    _symbolMappings.insert_or_assign(c.name, CharFont(c.code, c.font));
  }
}

sptr<TeXFont> DefaultTeXFont::copy() {
  return sptrOf<DefaultTeXFont>(
    _size, _factor, _isBold, _isRoman, _isSs, _isTt, _isIt);
}

Char DefaultTeXFont::getChar(wchar_t c, const vector<CharFont*>& cf, TexStyle style) {
  int kind, offset;
  if (c >= '0' && c <= '9') {
    kind = NUMBERS;
    offset = c - '0';
  } else if (c >= 'a' && c <= 'z') {
    kind = SMALL;
    offset = c - 'a';
  } else if (c >= 'A' && c <= 'Z') {
    kind = CAPITAL;
    offset = c - 'A';
  } else {
    kind = IS_UNICODE;
    offset = c;
  }
  // if no mapping for the character's range, then use the default style
  auto x = cf[kind];
  if (x == nullptr) return getDefaultChar(c, style);
  return getChar(CharFont(x->chr + offset, x->fontId), style);
}

Char DefaultTeXFont::getDefaultChar(wchar_t c, TexStyle style) {
  // the default text style mappings will always exist,
  // because it's checked during parsing
  if (c >= '0' && c <= '9') return getChar(c, _defaultTextStyleMappings[NUMBERS], style);
  // small letter
  if (c >= 'a' && c <= 'z') return getChar(c, _defaultTextStyleMappings[SMALL], style);
  // capital
  return getChar(c, _defaultTextStyleMappings[CAPITAL], style);
}

Char DefaultTeXFont::getChar(
  wchar_t c,
  const string& textStyle,
  TexStyle style) {
  // find first
  auto i = _textStyleMappings.find(textStyle);
  if (i == _textStyleMappings.end()) throw ex_text_style_mapping_not_found(textStyle);
  return getChar(c, i->second, style);
}

Char DefaultTeXFont::getChar(const CharFont& c, TexStyle style) {
  CharFont cf = c;
  float fsize = getSizeFactor(style);
  int id = _isBold ? cf.boldFontId : cf.fontId;
  auto info = getInfo(id);

  if (_isBold && cf.fontId == cf.boldFontId) {
    id = info->getBoldId();
    info = getInfo(id);
    cf = CharFont(cf.chr, id);
  }
  if (_isRoman) {
    id = info->getRomanId();
    info = getInfo(id);
    cf = CharFont(cf.chr, id);
  }
  if (_isSs) {
    id = info->getSsId();
    info = getInfo(id);
    cf = CharFont(cf.chr, id);
  }
  if (_isTt) {
    id = info->getTtId();
    info = getInfo(id);
    cf = CharFont(cf.chr, id);
  }
  if (_isIt) {
    id = info->getItId();
    info = getInfo(id);
    cf = CharFont(cf.chr, id);
  }

#ifdef HAVE_LOG
  __dbg(
    ANSI_COLOR_GREEN "{ char: %c, font id: %d, face: %u }\n" ANSI_RESET,
    cf.chr,
    id,
    info->font().id);
#endif

  return Char(cf.chr, id, getMetrics(cf, _factor * fsize));
}

Char DefaultTeXFont::getChar(
  const string& symbolName, TexStyle style) {
  // find first
  auto i = _symbolMappings.find(symbolName);
  // no symbol mapping found
  if (i == _symbolMappings.end()) throw ex_symbol_mapping_not_found(symbolName);
  return getChar(i->second, style);
}

sptr<Metrics> DefaultTeXFont::getMetrics(const CharFont& cf, float size) {
  auto info = getInfo(cf.fontId);
  const float* m = info->getMetrics(cf.chr);
  Metrics* met = new Metrics(
    m[WIDTH], m[HEIGHT], m[DEPTH], m[IT], size * Formula::PIXELS_PER_POINT, size);
  return sptr<Metrics>(met);
}

Extension* DefaultTeXFont::getExtension(const Char& c, TexStyle style) {
  int fc = c.getFontCode();
  float s = getSizeFactor(style);
  // construct Char for every part
  auto info = getInfo(fc);
  const int* ext = info->getExtension(c.getChar());
  // 4 parts of extensions, TOP, MID, REP, BOT
  Char* parts[4] = {nullptr};
  for (int i = 0; i < 4; i++) {
    if (ext[i] == NONE) {
      parts[i] = nullptr;
    } else {
      auto m = getMetrics(CharFont(ext[i], fc), s);
      parts[i] = new Char(ext[i], fc, m);
    }
  }
  return new Extension(parts[TOP], parts[MID], parts[REP], parts[BOT]);
}

float DefaultTeXFont::getKern(const CharFont& left, const CharFont& right, TexStyle style) {
  if (left.fontId == right.fontId) {
    auto info = getInfo(left.fontId);
    return info->getKern(left.chr, right.chr, getSizeFactor(style) * Formula::PIXELS_PER_POINT);
  }
  return 0;
}

sptr<CharFont> DefaultTeXFont::getLigature(const CharFont& left, const CharFont& right) {
  if (left.fontId == right.fontId) {
    auto info = getInfo(left.fontId);
    return info->getLigture(left.chr, right.chr);
  }
  return nullptr;
}

int DefaultTeXFont::getMuFontId() {
  return _generalSettings.at("mufontid");
}

Char DefaultTeXFont::getNextLarger(const Char& c, TexStyle style) {
  auto info = getInfo(c.getFontCode());
  auto ch = info->getNextLarger(c.getChar());
  return Char(ch->chr, ch->fontId, getMetrics(*ch, getSizeFactor(style)));
}

float DefaultTeXFont::getSpace(TexStyle style) {
  int spaceFontId = _generalSettings.at("spacefontid");
  auto info = getInfo(spaceFontId);
  return info->getSpace(getSizeFactor(style) * Formula::PIXELS_PER_POINT);
}

#include "res/reg/builtin_font_reg.h"
#include "res/reg/builtin_syms_reg.h"

void DefaultTeXFont::_init_() {
  FontInfo::__register(FontSetBuiltin());
  __default_general_settings();
  __default_text_style_mapping();
  __register_symbols_set(SymbolsSetBuiltin());
  registerAlphabets();

#ifdef HAVE_LOG
  log();
#endif
}

void DefaultTeXFont::_free_() {
  delete[] _defaultTextStyleMappings;
  for (auto f : _textStyleMappings) {
    vector<CharFont*> x = f.second;
    for (auto i : x) {
      if (i != nullptr) delete i;
    }
  }
  FontInfo::__free();
}

#ifdef HAVE_LOG
#include <iomanip>
void DefaultTeXFont::log() {
  // default text style mappings
  __log << "\nDEFAULT TEXT STYLE MAPPINGS: { ";
  for (int i = 0; i < 4; i++) __log << _defaultTextStyleMappings[i] << "; ";
  __log << "}\n\n";
  // text style mappings
  __log << "TEXT STYLE MAPPINGS:" << endl;
  for (auto i : _textStyleMappings) {
    __log << "  " << i.first << ":" << endl;
    for (auto j : i.second) {
      if (j == nullptr)
        __log << "\tnull" << endl;
      else
        __log << "\t" << *j << endl;
    }
    __log << endl;
  }
  __log << endl;
  // parameters
  __log << "PARAMETERS:" << endl;
  for (auto i : _parameters) __log << setw(20) << i.first << " : " << i.second << endl;
  __log << endl;
  // general settings
  __log << "GENERALSETTINGS:" << endl;
  for (auto i : _generalSettings) __log << setw(20) << i.first << " : " << i.second << endl;
  __log << endl;
  // symbol mappings
  __log << "SYMBOL MAPPINGS:" << endl
        << "\t";
  for (auto i : _symbolMappings) __log << i.first << "; ";
  __log << "\n\n";
  // font information
  __log << "FONTINFOS:" << endl;
  for (auto i : FontInfo::__infos()) __log << *i;
  __log << endl;
}
#endif
