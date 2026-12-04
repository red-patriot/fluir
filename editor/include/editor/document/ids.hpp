#ifndef FLUIR_EDITOR_DOCUMENT_IDS_HPP
#define FLUIR_EDITOR_DOCUMENT_IDS_HPP

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"

namespace fluir::editor {

  /** Returns a new ID at the given scope that is guaranteed to not collide with any existing IDs. */
  fluir::ID nextId(const pt::ParseTree& tree, const fluir::FullID& scope);

}  // namespace fluir::editor

#endif
