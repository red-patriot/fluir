#ifndef FLUIR_EDITOR_DOCUMENT_DOC_COMMAND_HPP
#define FLUIR_EDITOR_DOCUMENT_DOC_COMMAND_HPP

#include "compiler/frontend/parse_tree/parse_tree.hpp"

namespace fluir::editor {

  /** An undoable edit on the parse tree. */
  class DocCommand {
   public:
    virtual ~DocCommand() = default;
    /** Executes the command over the given tree */
    virtual void execute(pt::ParseTree& tree) = 0;
    /** Undoes the action done by `execute`. */
    virtual void undo(pt::ParseTree& tree) = 0;
  };

}  // namespace fluir::editor

#endif
