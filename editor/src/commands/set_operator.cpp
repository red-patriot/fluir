#include "editor/commands/set_operator.hpp"

#include <utility>

#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  SetOperator::SetOperator(fluir::FullID operatorID, fluir::Operator op) :
    operatorID_(std::move(operatorID)), op_(op) { }

  void SetOperator::execute(pt::ParseTree& tree) { swap(tree); }

  void SetOperator::undo(pt::ParseTree& tree) { swap(tree); }

  void SetOperator::swap(pt::ParseTree& tree) {
    if (auto* binary = elementAt<pt::Binary>(tree, operatorID_)) {
      std::swap(binary->op, op_);
    } else if (auto* unary = elementAt<pt::Unary>(tree, operatorID_)) {
      std::swap(unary->op, op_);
    }
  }

}  // namespace fluir::editor
