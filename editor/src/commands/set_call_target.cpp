#include "editor/commands/set_call_target.hpp"

#include <utility>

#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  SetCallTarget::SetCallTarget(fluir::FullID callID, std::string target) :
    callID_(std::move(callID)), target_(std::move(target)) { }

  void SetCallTarget::execute(pt::ParseTree& tree) { swap(tree); }

  void SetCallTarget::undo(pt::ParseTree& tree) { swap(tree); }

  void SetCallTarget::swap(pt::ParseTree& tree) {
    if (auto* call = elementAt<pt::Call>(tree, callID_)) {
      std::swap(call->target, target_);
    }
  }

}  // namespace fluir::editor
