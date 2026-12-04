#ifndef FLUIR_EDITOR_COMMANDS_DELETE_PARAMETER_HPP
#define FLUIR_EDITOR_COMMANDS_DELETE_PARAMETER_HPP

#include <cstddef>
#include <optional>
#include <vector>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Deletes a function parameter. */
  class DeleteParameter : public DocCommand {
   public:
    DeleteParameter(fluir::ID fnId, fluir::ID paramId);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    fluir::ID fnId_;
    fluir::ID paramId_;
    std::optional<pt::FunctionParameter> removed_;
    std::ptrdiff_t position_ = 0;          /**< Where the removed parameter was */
    std::vector<pt::Conduit> cutConduits_; /**< Originals of the conduits touched by this command */
  };

}  // namespace fluir::editor

#endif
