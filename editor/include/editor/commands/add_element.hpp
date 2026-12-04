#ifndef FLUIR_EDITOR_COMMANDS_ADD_ELEMENT_HPP
#define FLUIR_EDITOR_COMMANDS_ADD_ELEMENT_HPP

#include <variant>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Adds an element to a given scope. */
  class AddElement : public DocCommand {
   public:
    /** Adds a node to the block at `scope` */
    AddElement(fluir::FullID scope, pt::Node node);
    /** Adds a top-level declaration */
    explicit AddElement(pt::Declaration declaration);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    fluir::FullID scope_;                             /**< The scope to add the element in */
    std::variant<pt::Node, pt::Declaration> element_; /**< The prototype of the element to add */
  };

}  // namespace fluir::editor

#endif
