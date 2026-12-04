#ifndef FLUIR_EDITOR_COMMANDS_MOVE_PORT_HPP
#define FLUIR_EDITOR_COMMANDS_MOVE_PORT_HPP

#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Slides a conditional's port along its wall. */
  class MovePort : public DocCommand {
   public:
    MovePort(fluir::FullID conditionalId, fluir::ID innerId, int y);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    void swap(pt::ParseTree& tree);

    fluir::FullID conditionalId_;
    fluir::ID innerId_;
    int y_;
  };

}  // namespace fluir::editor

#endif
