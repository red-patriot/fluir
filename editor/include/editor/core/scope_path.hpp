#ifndef FLUIR_EDITOR_CORE_SCOPE_PATH_HPP
#define FLUIR_EDITOR_CORE_SCOPE_PATH_HPP

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"

namespace fluir::editor {

  // The ID of a THEN branch in a conditional
  inline constexpr fluir::ID THEN_BRANCH_ID = 1;
  // The ID of an ELSE branch in a conditional
  inline constexpr fluir::ID ELSE_BRANCH_ID = 2;
  // TODO: Unify these defs with the ones in the compiler

  /** Returns the block with the given id in the tree. */
  const pt::Block* blockAt(const pt::ParseTree& tree, const fluir::FullID& id);
  pt::Block* blockAt(pt::ParseTree& tree, const fluir::FullID& id);

}  // namespace fluir::editor

#endif
