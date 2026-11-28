#ifndef FLUIR_EDITOR_DIAGRAM_CONSTANT_HPP
#define FLUIR_EDITOR_DIAGRAM_CONSTANT_HPP

#include <variant>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/core/editor_context.hpp"
#include "editor/diagram/node.hpp"
#include "editor/diagram/shape/line_edit.hpp"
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
    void storeLocation(const FlowGraphLocation& location) override { data_.location = location; }
    void arrange() override;
    std::variant<shape::Toggle*, shape::LineEdit*> addField();

    pt::Constant data_;
    Terminals terminals_;
    std::variant<shape::Toggle*, shape::LineEdit*> field_; /**< Toggle for BOOL, text otherwise */
  };
}  // namespace fluir::editor::diagram

#endif
