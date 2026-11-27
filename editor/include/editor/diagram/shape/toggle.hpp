#ifndef FLUIR_EDITOR_DIAGRAM_SHAPE_TOGGLE_HPP
#define FLUIR_EDITOR_DIAGRAM_SHAPE_TOGGLE_HPP

#include <functional>
#include <QGraphicsItem>
#include <QRectF>

#include "editor/core/editor_context.hpp"
#include "editor/core/geometry.hpp"

namespace fluir::editor::diagram::shape {

  /** What a `Toggle` reads and writes its value through. */
  struct ToggleHooks {
    std::function<bool()> get;          /**< Gets the current value */
    std::function<void(bool)> set;      /**< Sets the new value */
    std::function<void()> onClick = {}; /**< Optionally called on a click */
  };

  /** A toggleable value that can swap between true/false. */
  class Toggle : public QGraphicsItem {
   public:
    Toggle(ToggleHooks hooks, const EditorContext& ctx, QGraphicsItem& parent);

    /** The value it shows. */
    bool value() const { return value_; }

    /** Shows the current value. */
    void refresh();
    /** Moves and resizes this shape to the rect. */
    void place(const Rect& rect);

    QRectF boundingRect() const override { return rect_; }
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

   protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;

   private:
    const EditorContext& ctx_;
    ToggleHooks hooks_;
    QRectF rect_;
    bool value_ = false;
  };

}  // namespace fluir::editor::diagram::shape

#endif
