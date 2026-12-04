#ifndef FLUIR_EDITOR_TEST_SCENE_TREE_HPP
#define FLUIR_EDITOR_TEST_SCENE_TREE_HPP

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/scene/module_scene.hpp"

namespace testutil {

  /** Returns the parse tree from the given scene. */
  fluir::pt::ParseTree sceneTree(const fluir::editor::ModuleScene& scene);

}  // namespace testutil

#endif
