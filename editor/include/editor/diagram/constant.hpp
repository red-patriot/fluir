#ifndef FLUIR_EDITOR_DIAGRAM_CONSTANT_HPP
#define FLUIR_EDITOR_DIAGRAM_CONSTANT_HPP

#include <variant>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/core/editor_context.hpp"
#include "editor/diagram/node.hpp"
#include "editor/diagram/shape/line_edit.hpp"
#include "editor/diagram/shape/text_edit.hpp"
#include "editor/diagram/shape/toggle.hpp"
#include "editor/diagram/terminal.hpp"

namespace fluir::editor::diagram {
  /** Display element for a literal value. */
  class Constant : public FluirNode {
   public:
    Constant(pt::Constant data, const EditorContext& ctx, QGraphicsItem* parent);

    const pt::Constant& data() const { return data_; }
    fluir::ID id() const override { return data_.id; }
    const FlowGraphLocation& location() const override { return data_.location; }
    /** Displays the given data. */
    void show(const pt::Constant& data);
    Limits<Vec2i> sizeLimits() const override;

    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

   private:
    using ValueField = std::variant<shape::Toggle*, shape::LineEdit*, shape::TextEdit*>;

    void storeLocation(const FlowGraphLocation& location) override { data_.location = location; }
    void arrange() override;
    ValueField addField();

    pt::Constant data_;
    Terminals terminals_;
    ValueField field_; /**< Shows and edits the current value. */
  };
}  // namespace fluir::editor::diagram

#endif
