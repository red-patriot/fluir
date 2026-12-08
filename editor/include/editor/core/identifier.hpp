#pragma once

#include <string_view>

namespace fluir::editor {

  /** True for a non-empty ASCII `[A-Za-z_][A-Za-z0-9_]*`. */
  bool isValidIdentifier(std::string_view name);

  /** Returns whether the given string is a valid qualified identifier.
   * Valid qualified identifiers are a set of valid identifiers separated by '.'.
   */
  bool isValidQualifiedIdentifier(std::string_view name);
}  // namespace fluir::editor
