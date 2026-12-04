#include "editor/diagram/shape/line_edit.hpp"

#include <utility>

namespace fluir::editor::diagram::shape {

  LineEdit::LineEdit(LineEditHooks hooks, FieldLook look, const EditorContext& ctx, QGraphicsItem& parent) :
    TextField({.get = std::move(hooks.get),
               .set = std::move(hooks.set),
               .accepts = std::move(hooks.accepts),
               .display = std::move(hooks.display),
               .onClick = std::move(hooks.onClick)},
              false,
              look,
              ctx,
              parent) { }

}  // namespace fluir::editor::diagram::shape
