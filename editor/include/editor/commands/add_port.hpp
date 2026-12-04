#ifndef FLUIR_EDITOR_COMMANDS_ADD_PORT_HPP
#define FLUIR_EDITOR_COMMANDS_ADD_PORT_HPP

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Appends a port to a conditional's inputs or outputs. */
  class AddPort : public DocCommand {
   public:
    AddPort(fluir::FullID conditionalId, bool output, pt::BlockPort data);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    fluir::FullID conditionalId_;
    bool output_;
    pt::BlockPort data_;
  };

}  // namespace fluir::editor

#endif
