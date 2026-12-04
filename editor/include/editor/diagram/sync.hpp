#ifndef FLUIR_EDITOR_DIAGRAM_SYNC_HPP
#define FLUIR_EDITOR_DIAGRAM_SYNC_HPP

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/scene/module_scene.hpp"

namespace fluir::editor::diagram {

  /** Syncs the tree's elements on the given scene */
  void sync(const pt::ParseTree& tree, ModuleScene& scene);

}  // namespace fluir::editor::diagram

#endif
