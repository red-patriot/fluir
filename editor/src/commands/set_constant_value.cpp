#include "editor/commands/set_constant_value.hpp"

#include <utility>

#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  SetConstantValue::SetConstantValue(fluir::FullID constantID, std::string value) :
    constantID_(std::move(constantID)), value_(std::move(value)) { }

  void SetConstantValue::execute(pt::ParseTree& tree) { swap(tree); }

  void SetConstantValue::undo(pt::ParseTree& tree) { swap(tree); }

  void SetConstantValue::swap(pt::ParseTree& tree) {
    if (auto* constant = elementAt<pt::Constant>(tree, constantID_)) {
      std::swap(constant->value, value_);
    }
  }

}  // namespace fluir::editor
