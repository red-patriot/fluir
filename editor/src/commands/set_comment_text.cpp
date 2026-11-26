#include "editor/commands/set_comment_text.hpp"

#include <utility>

#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  SetCommentText::SetCommentText(fluir::FullID commentID, std::string text) :
    commentID_(std::move(commentID)), text_(std::move(text)) { }

  void SetCommentText::execute(pt::ParseTree& tree) { swap(tree); }

  void SetCommentText::undo(pt::ParseTree& tree) { swap(tree); }

  void SetCommentText::swap(pt::ParseTree& tree) {
    if (auto* comment = elementAt<pt::Comment>(tree, commentID_)) {
      std::swap(comment->text, text_);
    }
  }

}  // namespace fluir::editor
