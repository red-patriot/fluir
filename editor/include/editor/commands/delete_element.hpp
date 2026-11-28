#ifndef FLUIR_EDITOR_COMMANDS_DELETE_ELEMENT_HPP
#define FLUIR_EDITOR_COMMANDS_DELETE_ELEMENT_HPP

#include <variant>
#include <vector>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Deletes an element and every conduit end to or from it. */
  class DeleteElement : public DocCommand {
   public:
    explicit DeleteElement(fluir::FullID id);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    using NodeHandle = pt::Block::Nodes::node_type;
    using DeclarationHandle = decltype(pt::ParseTree::declarations)::node_type;

    void cutConduits(pt::Block& block);

    fluir::FullID id_;                                    /**< The id of the element to remove */
    std::variant<NodeHandle, DeclarationHandle> removed_; /**< Element that was removed, or empty if nothing was */
    std::vector<pt::Conduit> cutConduits_;                /**< Originals of the conduits touched by this command */
  };

}  // namespace fluir::editor

#endif
