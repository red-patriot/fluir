#ifndef FLUIR_EDITOR_COMMANDS_SET_CALL_ARG_NAME_HPP
#define FLUIR_EDITOR_COMMANDS_SET_CALL_ARG_NAME_HPP

#include <string>

#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Renames the call argument with the given index. */
  class SetCallArgName : public DocCommand {
   public:
    SetCallArgName(fluir::FullID callID, int argIndex, std::string name);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    void swap(pt::ParseTree& tree);

    fluir::FullID callID_;
    int argIndex_;
    std::string name_;
  };

}  // namespace fluir::editor

#endif
