#include "editor/commands/delete_return.hpp"

#include "editor/commands/cut_conduits.hpp"
#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  DeleteReturn::DeleteReturn(fluir::ID fnId) : fnId_(fnId) { }

  void DeleteReturn::execute(pt::ParseTree& tree) {
    removed_.reset();
    cutConduits_.clear();
    auto* function = elementAt<pt::FunctionDecl>(tree, {fnId_});
    if (!function || !function->output || !function->output->ret) {
      return;
    }
    removed_ = function->output->ret;
    function->output->ret.reset();
    cutConduits_ = cutConduits(
      function->body,
      [](const pt::Conduit&) { return false; },
      [this](const pt::Conduit::Output& output) { return output.target == removed_->id; });
  }

  void DeleteReturn::undo(pt::ParseTree& tree) {
    auto* function = elementAt<pt::FunctionDecl>(tree, {fnId_});
    if (!removed_ || !function || !function->output) {
      return;
    }
    function->output->ret = removed_;
    restoreConduits(function->body, cutConduits_);
  }

}  // namespace fluir::editor
