#ifndef FLUIR_EDITOR_COMMANDS_ADD_PARAMETER_HPP
#define FLUIR_EDITOR_COMMANDS_ADD_PARAMETER_HPP

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Appends a parameter to the given function. Throws if the function already has a parameter with this id. */
  class AddParameter : public DocCommand {
   public:
    AddParameter(fluir::ID fnId, pt::FunctionParameter data);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    fluir::ID fnId_;
    pt::FunctionParameter data_;
  };

}  // namespace fluir::editor

#endif
