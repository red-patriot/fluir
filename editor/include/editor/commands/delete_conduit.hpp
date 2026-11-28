#ifndef FLUIR_EDITOR_COMMANDS_DELETE_CONDUIT_HPP
#define FLUIR_EDITOR_COMMANDS_DELETE_CONDUIT_HPP

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Deletes a conduit. */
  class DeleteConduit : public DocCommand {
   public:
    explicit DeleteConduit(fluir::FullID path);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    fluir::FullID path_;                     /**< The full id of the deleted conduit */
    pt::Block::Conduits::node_type removed_; /**< The deleted conduit, or empty if none was */
  };

}  // namespace fluir::editor

#endif
