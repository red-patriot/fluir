#ifndef FLUIR_EDITOR_DIAGRAM_ADD_HPP
#define FLUIR_EDITOR_DIAGRAM_ADD_HPP

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/core/geometry.hpp"
#include "editor/diagram/scope.hpp"
#include "editor/scene/module_scene.hpp"

namespace fluir::editor::diagram {

  /** Adds a copy of the prototype to the scope. Sets the position to point, and id to the next available one. */
  void addNode(Scope& scope, const pt::Node& prototype, Vec2i point);

  /** Adds a copy of the prototype to the scene. Sets the position to point, and the id to the next available one. */
  void addDeclaration(ModuleScene& scene, const pt::Declaration& prototype, Vec2i point);

}  // namespace fluir::editor::diagram

#endif
