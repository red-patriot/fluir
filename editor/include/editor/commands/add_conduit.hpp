#ifndef FLUIR_EDITOR_COMMANDS_ADD_CONDUIT_HPP
#define FLUIR_EDITOR_COMMANDS_ADD_CONDUIT_HPP

#include <vector>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Adds a conduit to a block and cuts any other feed of its sinks. */
  class AddConduit : public DocCommand {
   public:
    AddConduit(fluir::FullID scope, pt::Conduit conduit);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    fluir::FullID scope_;                  /**< The scope to add the conduit in */
    pt::Conduit conduit_;                  /**< The prototype of the conduit to add */
    std::vector<pt::Conduit> cutConduits_; /**< Originals of the conduits touched by this command */
  };

}  // namespace fluir::editor

#endif
