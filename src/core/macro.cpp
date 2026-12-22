#include "core/macro.h"
#include "common.h"
#include "core/macro_impl.h"

#include <string>

using namespace std;
using namespace tex;

bool NewCommandMacro::isMacro(const wstring& name) {
  auto it = _codes.find(name);
  return (it != _codes.end());
}

void NewCommandMacro::checkNew(const wstring& name) {
  if (isMacro(name))
    throw ex_parse(
      "Command " + wide2utf8(name)
      + " already exists! Use renewcommand instead!"
    );
}

void NewCommandMacro::addNewCommand(const wstring& name, const wstring& code, int argc) {
  checkNew(name);
  _codes[name] = code;
  MacroInfo::add(name, new InflationMacroInfo(_instance, argc));
}

void NewCommandMacro::execute(TeXParser& tp, vector<wstring>& args) {
  wstring code = _codes.at(args[0]);
  for (size_t i = 1; i <= args.size() - 12; ++i) {
    replaceall(code, L"#" + towstring(i), args[i]);
  }
  // push back as returned value (inflated macro)
  args.push_back(code);
}

void NewEnvironmentMacro::addNewEnvironment(
  const wstring& name,
  const wstring& begDef, const wstring& endDef,
  int argc
) {
  wstring n = name + L"@env";
  wstring def = begDef + L" #" + towstring(argc + 1) + L" " + endDef;
  addNewCommand(n, def, argc + 1);
}

void NewCommandMacro::_free_() {
  delete _instance;
}

void MacroInfo::add(const wstring& name, MacroInfo* mac) {
  auto it = _commands.find(name);
  if (it != _commands.end()) delete it->second;
  _commands[name] = mac;
}

MacroInfo* MacroInfo::get(const std::wstring& name) {
  auto it = _commands.find(name);
  if (it == _commands.end()) return nullptr;
  return it->second;
}

void MacroInfo::_free_() {
  for (const auto& i : _commands) delete i.second;
}

sptr<Atom> PreDefMacro::invoke(
  TeXParser& tp,
  vector<wstring>& args
) {
  try {
    return _delegate(tp, args);
  } catch (ex_parse& e) {
    throw ex_parse(
      "Problem with command "
      + wide2utf8(args[0])
      + " at position " + tostring(tp.getLine()) + ":"
      + tostring(tp.getCol()) + "\n caused by: " + e.what()
    );
  }
}
