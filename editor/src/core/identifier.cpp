#include "editor/core/identifier.hpp"

#include <algorithm>

#include <re2/re2.h>

namespace fluir::editor {

  namespace {
    bool isAlpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
    bool isAlnum(char c) { return isAlpha(c) || (c >= '0' && c <= '9'); }
  }  // namespace

  bool isValidIdentifier(std::string_view name) {
    static const RE2 identifierRe{R"([A-Za-z_][A-Za-z0-9_]*)"};
    return RE2::FullMatch(name, identifierRe);
  }

  bool isValidQualifiedIdentifier(std::string_view name) {
    static const RE2 qualifiedIdentifierRe{R"(\.?[A-Za-z_][A-Za-z0-9_]*(\.[A-Za-z_][A-Za-z0-9_]*)*)"};
    return RE2::FullMatch(name, qualifiedIdentifierRe);
  }

}  // namespace fluir::editor
