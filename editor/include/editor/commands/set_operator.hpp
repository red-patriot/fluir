#ifndef FLUIR_EDITOR_COMMANDS_SET_OPERATOR_HPP
#define FLUIR_EDITOR_COMMANDS_SET_OPERATOR_HPP

#include "compiler/models/id.hpp"
#include "compiler/models/operator.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Sets the operator. */
  class SetOperator : public DocCommand {
   public:
    SetOperator(fluir::FullID operatorID, fluir::Operator op);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    void swap(pt::ParseTree& tree);

    fluir::FullID operatorID_;
    fluir::Operator op_;
  };

}  // namespace fluir::editor

#endif
