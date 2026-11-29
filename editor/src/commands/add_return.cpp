#include "editor/commands/add_return.hpp"

#include <stdexcept>
#include <utility>

#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  AddReturn::AddReturn(fluir::ID fnId, pt::FunctionReturn data) : fnId_(fnId), data_(std::move(data)) { }

  void AddReturn::execute(pt::ParseTree& tree) {
    auto* function = elementAt<pt::FunctionDecl>(tree, {fnId_});
    if (!function) {
      return;
    }
    if (!function->output) {
      function->output.emplace();
    }
    if (function->output->ret) {
      throw std::logic_error("AddReturn: function already has a return");
    }
    function->output->ret = data_;
  }

  void AddReturn::undo(pt::ParseTree& tree) {
    auto* function = elementAt<pt::FunctionDecl>(tree, {fnId_});
    if (function && function->output) {
      function->output->ret.reset();
    }
  }

}  // namespace fluir::editor
