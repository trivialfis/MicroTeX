#include <microtex/layout.h>

#include <future>
#include <iostream>
#include <stdexcept>

using namespace microtex;

namespace {
void check(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}

struct Provider : TextProvider {
  explicit Provider(TextId first) : next(first) {}
  TextId next;
  std::string shaped;
  FontId face{};

  TextId glyph(const Font& font, char32_t) override {
    const auto fonts = Engine::fonts();
    check(font.id < fonts.size() && !font.data.empty() &&
          font.data.data() == fonts[font.id].data.data(), "Unknown embedded face");
    face = font.id;
    return next++;
  }
  Measured text(const TextStyle&, std::string_view utf8) override {
    shaped = utf8;
    return {next++, 15, 10, 7};
  }
};

void checkRequest(const Engine& engine, TextId first) {
  Provider provider(first);
  auto layout = engine.layout(R"(\begin{aligned}\sum_{i\\j} x &= \overrightarrow{xy} \\ z &= \frac{a}{b}\end{aligned})",
                              {Style::Display, 16}, provider);
  check(layout.metrics().baseline > 0, "Missing baseline");
  bool rule = false;
  for (const auto& op : layout.operations()) {
    if (auto text = std::get_if<Text>(&op.value))
      check(text->index >= first && text->index < provider.next, "Foreign text ID");
    else
      rule = true;
  }
  check(rule && provider.next > first, "Missing fraction rule or glyphs");
}
}  // namespace

int main() try {
  Engine engine;
  auto other = std::async(std::launch::async, [&] { checkRequest(engine, 1000); });
  checkRequest(engine, 0);
  other.get();

  Provider provider(42);
  const Options options{Style::Inline, 20};
  engine.layout("x", options, provider);
  auto italic = provider.face;
  engine.layout(R"(\mathrm{x})", options, provider);
  check(provider.face != italic, "Roman and italic use the same face");
  Engine{}.layout("x", options, provider);
  check(provider.face == italic, "Font ID changed across engines");

  bool rejected = false;
  try {
    engine.layout(R"(\begin{aligned}\sum_{i&j} x\end{aligned})", options, provider);
  } catch (const std::exception&) {
    rejected = true;
  }
  check(rejected, "Invalid nested array separator accepted");
  auto text = engine.layout("\\Text{\xf0\x9f\x99\x82}", options, provider);
  check(provider.shaped == "\xf0\x9f\x99\x82" && text.metrics().baseline == 14,
        "Shaped text or baseline changed");
  auto colored = engine.layout("\\textcolor{black}{x}+\xd0\x96", options, provider);
  auto ops = colored.operations();
  check(ops.size() >= 2 && ops.front().ink == 0xff000000u && !ops.back().ink,
        "Explicit black must not inherit");
} catch (const std::exception& e) {
  std::cerr << e.what() << '\n';
  return 1;
}
