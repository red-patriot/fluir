#ifndef FLUIR_EDITOR_COMMANDS_ADD_RETURN_HPP
#define FLUIR_EDITOR_COMMANDS_ADD_RETURN_HPP

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Adds a return to the given function. Throws if the function already has one. */
  class AddReturn : public DocCommand {
   public:
    AddReturn(fluir::ID fnId, pt::FunctionReturn data);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    fluir::ID fnId_;
    pt::FunctionReturn data_;
  };

}  // namespace fluir::editor

#endif
