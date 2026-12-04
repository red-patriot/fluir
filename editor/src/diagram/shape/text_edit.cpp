#include "editor/diagram/shape/text_edit.hpp"

#include <utility>

namespace fluir::editor::diagram::shape {

  TextEdit::TextEdit(TextEditHooks hooks, FieldLook look, const EditorContext& ctx, QGraphicsItem& parent) :
    TextField({.get = std::move(hooks.get),
               .set = std::move(hooks.set),
               .accepts = std::move(hooks.accepts),
               .display = std::move(hooks.display),
               .onClick = std::move(hooks.onClick)},
              true,
              look,
              ctx,
              parent) { }

}  // namespace fluir::editor::diagram::shape
