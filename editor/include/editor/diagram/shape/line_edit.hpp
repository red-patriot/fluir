#ifndef FLUIR_EDITOR_DIAGRAM_SHAPE_LINE_EDIT_HPP
#define FLUIR_EDITOR_DIAGRAM_SHAPE_LINE_EDIT_HPP

#include <functional>
#include <string>

#include "editor/diagram/shape/text_field.hpp"

namespace fluir::editor::diagram::shape {

  /** What a `LineEdit` reads and writes its value through. */
  struct LineEditHooks {
    std::function<std::string()> get;                     /**< Gets the current text */
    std::function<void(std::string)> set;                 /**< Sets the new value */
    std::function<bool(const std::string&)> accepts = {}; /**< Optionally select which values are valid */
    std::function<std::string()> display = {};            /**< Optional pretty text to display, shows get if absent */
    std::function<void()> onClick = {};                   /**< Called on Click */
  };

  /** A typed line of text with an optional pretty text display. */
  class LineEdit : public TextField {
   public:
    LineEdit(LineEditHooks hooks, FieldLook look, const EditorContext& ctx, QGraphicsItem& parent);
  };

}  // namespace fluir::editor::diagram::shape

#endif
