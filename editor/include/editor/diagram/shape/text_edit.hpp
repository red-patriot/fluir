#ifndef FLUIR_EDITOR_DIAGRAM_SHAPE_TEXT_EDIT_HPP
#define FLUIR_EDITOR_DIAGRAM_SHAPE_TEXT_EDIT_HPP

#include <functional>
#include <string>

#include "editor/diagram/shape/text_field.hpp"

namespace fluir::editor::diagram::shape {
  /** What a `TextEdit` reads and writes its value through. */
  struct TextEditHooks {
    std::function<std::string()> get;                     /**< Gets the current text */
    std::function<void(std::string)> set;                 /**< Sets the new value */
    std::function<bool(const std::string&)> accepts = {}; /**< Optionally select which values are valid */
    std::function<std::string()> display = {};            /**< Optional pretty text to display, shows get if absent */
    std::function<void()> onClick = {};                   /**< Called on Click */
  };

  /** A multiline text edit that word-wraps. */
  class TextEdit : public TextField {
   public:
    TextEdit(TextEditHooks hooks, FieldLook look, const EditorContext& ctx, QGraphicsItem& parent);
  };
}  // namespace fluir::editor::diagram::shape

#endif
