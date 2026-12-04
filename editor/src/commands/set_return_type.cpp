#include "editor/commands/set_return_type.hpp"

#include <utility>

#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  SetReturnType::SetReturnType(fluir::ID fnId, std::string type) : fnId_(fnId), type_(std::move(type)) { }

  void SetReturnType::execute(pt::ParseTree& tree) { swap(tree); }

  void SetReturnType::undo(pt::ParseTree& tree) { swap(tree); }

  void SetReturnType::swap(pt::ParseTree& tree) {
    auto* function = elementAt<pt::FunctionDecl>(tree, {fnId_});
    if (function && function->output && function->output->ret) {
      std::swap(function->output->ret->typeName, type_);
    }
  }

}  // namespace fluir::editor
