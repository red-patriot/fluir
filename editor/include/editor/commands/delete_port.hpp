#ifndef FLUIR_EDITOR_COMMANDS_DELETE_PORT_HPP
#define FLUIR_EDITOR_COMMANDS_DELETE_PORT_HPP

#include <cstddef>
#include <optional>
#include <vector>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Deletes a conditional's input (except the condition) or output port. */
  class DeletePort : public DocCommand {
   public:
    DeletePort(fluir::FullID conditionalId, fluir::ID innerId);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    struct Removed {
      bool output;
      std::ptrdiff_t position;
      pt::BlockPort data;
    };

    fluir::FullID conditionalId_;
    fluir::ID innerId_;
    std::optional<Removed> removed_;
    // Conduits touched by this command
    std::vector<pt::Conduit> outerConduits_;
    std::vector<pt::Conduit> thenConduits_;
    std::vector<pt::Conduit> elseConduits_;
  };

}  // namespace fluir::editor

#endif
