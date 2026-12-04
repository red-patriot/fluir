#include "editor/commands/rename.hpp"

#include <utility>

#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  Rename::Rename(fluir::ID fnId, std::string name) : fnId_(fnId), name_(std::move(name)) { }

  void Rename::execute(pt::ParseTree& tree) { swap(tree); }

  void Rename::undo(pt::ParseTree& tree) { swap(tree); }

  void Rename::swap(pt::ParseTree& tree) {
    if (auto* function = elementAt<pt::FunctionDecl>(tree, {fnId_})) {
      std::swap(function->name, name_);
    }
  }

}  // namespace fluir::editor
