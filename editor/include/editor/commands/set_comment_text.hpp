#ifndef FLUIR_EDITOR_COMMANDS_SET_COMMENT_TEXT_HPP
#define FLUIR_EDITOR_COMMANDS_SET_COMMENT_TEXT_HPP

#include <string>

#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Sets a comment's text. */
  class SetCommentText : public DocCommand {
   public:
    SetCommentText(fluir::FullID commentID, std::string text);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    void swap(pt::ParseTree& tree);

    fluir::FullID commentID_;
    std::string text_;
  };

}  // namespace fluir::editor

#endif
