#ifndef FLUIR_EDITOR_COMMANDS_SET_CALL_TARGET_HPP
#define FLUIR_EDITOR_COMMANDS_SET_CALL_TARGET_HPP

#include <string>

#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Sets the target of the given call. */
  class SetCallTarget : public DocCommand {
   public:
    SetCallTarget(fluir::FullID callID, std::string target);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    void swap(pt::ParseTree& tree);

    fluir::FullID callID_;
    std::string target_;
  };

}  // namespace fluir::editor

#endif
