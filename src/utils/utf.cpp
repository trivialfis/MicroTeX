#include "utf.h"
#include <stdexcept>

using namespace std;
using namespace tex;

string tex::wide2utf8(const std::wstring& src) {
  const wchar_t* in = src.c_str();
  string out;
  unsigned int codepoint = 0;
  for (; *in != 0; ++in) {
    if (*in >= 0xd800 && *in <= 0xdbff) {
      codepoint = ((*in - 0xd800) << 10) + 0x10000;
    } else {
      if (*in >= 0xdc00 && *in <= 0xdfff) {
        codepoint |= *in - 0xdc00;
      } else {
        codepoint = *in;
      }

      if (codepoint <= 0x7f) {
        out.append(1, static_cast<char>(codepoint));
      } else if (codepoint <= 0x7ff) {
        out.append(1, static_cast<char>(0xc0 | ((codepoint >> 6) & 0x1f)));
        out.append(1, static_cast<char>(0x80 | (codepoint & 0x3f)));
      } else if (codepoint <= 0xffff) {
        out.append(1, static_cast<char>(0xe0 | ((codepoint >> 12) & 0x0f)));
        out.append(1, static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
        out.append(1, static_cast<char>(0x80 | (codepoint & 0x3f)));
      } else {
        out.append(1, static_cast<char>(0xf0 | ((codepoint >> 18) & 0x07)));
        out.append(1, static_cast<char>(0x80 | ((codepoint >> 12) & 0x3f)));
        out.append(1, static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
        out.append(1, static_cast<char>(0x80 | (codepoint & 0x3f)));
      }
      codepoint = 0;
    }
  }
  return out;
}

wstring tex::utf82wide(std::string_view src) {
  wstring out;
  for (size_t i = 0; i < src.size();) {
    const unsigned char first = src[i++];
    if (first < 0x80) {
      out.push_back(first);
      continue;
    }
    if (first < 0xc2 || first > 0xf4) throw invalid_argument("Invalid UTF-8");
    const int count = first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
    char32_t cp = first & (0x3f >> count);
    for (int j = 0; j < count; ++j) {
      if (i == src.size() || (src[i] & 0xc0) != 0x80) throw invalid_argument("Invalid UTF-8");
      cp = (cp << 6) | (src[i++] & 0x3f);
    }
    if ((count == 2 && cp < 0x800) || (count == 3 && cp < 0x10000) ||
        (cp >= 0xd800 && cp <= 0xdfff) || cp > 0x10ffff)
      throw invalid_argument("Invalid UTF-8");
    if (sizeof(wchar_t) == 2 && cp > 0xffff) {
      cp -= 0x10000;
      out.push_back(static_cast<wchar_t>(0xd800 + (cp >> 10)));
      cp = 0xdc00 + (cp & 0x3ff);
    }
    out.push_back(static_cast<wchar_t>(cp));
  }
  return out;
}
