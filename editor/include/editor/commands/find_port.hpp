#ifndef FLUIR_EDITOR_COMMANDS_FIND_PORT_HPP
#define FLUIR_EDITOR_COMMANDS_FIND_PORT_HPP

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"

namespace fluir::editor {
  /** Returns the port of conditional with the given innerId or null. */
  pt::BlockPort* findPort(pt::Conditional& conditional, fluir::ID innerId);
}  // namespace fluir::editor

#endif
