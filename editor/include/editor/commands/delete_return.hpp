#ifndef FLUIR_EDITOR_COMMANDS_DELETE_RETURN_HPP
#define FLUIR_EDITOR_COMMANDS_DELETE_RETURN_HPP

#include <optional>
#include <vector>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Deletes a function return. */
  class DeleteReturn : public DocCommand {
   public:
    explicit DeleteReturn(fluir::ID fnId);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    fluir::ID fnId_;
    std::optional<pt::FunctionReturn> removed_;
    std::vector<pt::Conduit> cutConduits_; /**< Originals of the conduits touched by this command */
  };

}  // namespace fluir::editor

#endif
