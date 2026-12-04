#include "editor/commands/set_call_arg_name.hpp"

#include <cstddef>
#include <utility>

#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  SetCallArgName::SetCallArgName(fluir::FullID callID, int argIndex, std::string name) :
    callID_(std::move(callID)), argIndex_(argIndex), name_(std::move(name)) { }

  void SetCallArgName::execute(pt::ParseTree& tree) { swap(tree); }

  void SetCallArgName::undo(pt::ParseTree& tree) { swap(tree); }

  void SetCallArgName::swap(pt::ParseTree& tree) {
    auto* call = elementAt<pt::Call>(tree, callID_);
    if (call && argIndex_ >= 0 && std::cmp_less(argIndex_, call->arguments.size())) {
      std::swap(call->arguments[static_cast<std::size_t>(argIndex_)].name, name_);
    }
  }

}  // namespace fluir::editor
