#ifndef FLUIR_EDITOR_DIAGRAM_SHAPE_TEXT_FIELD_HPP
#define FLUIR_EDITOR_DIAGRAM_SHAPE_TEXT_FIELD_HPP

#include <functional>
#include <QGraphicsSceneContextMenuEvent>
#include <QGraphicsTextItem>
#include <QPainterPath>
#include <QSizeF>
#include <string>

#include "editor/core/editor_context.hpp"
#include "editor/core/geometry.hpp"
#include "editor/view/draw/draw_utils.hpp"

namespace fluir::editor::diagram::shape {

  /** Typed text field to edit. */
  class TextField : public QGraphicsTextItem {
   public:
    /** Whether the draft would commit. */
    bool isValid() const { return valid_; }

    /** Shows the current value. */
    void refresh();
    /** Moves and resizes this shape to the rect. */
    void place(const Rect& rect);

    QRectF boundingRect() const override { return {QPointF{}, size_}; }
    QPainterPath shape() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

   protected:
    struct Callbacks {
      std::function<std::string()> get;
      std::function<void(std::string)> set;
      std::function<bool(const std::string&)> accepts;
      std::function<std::string()> display;
      std::function<void()> onClick;
    };

    TextField(Callbacks callbacks, bool multiline, FieldLook look, const EditorContext& ctx, QGraphicsItem& parent);

    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void contextMenuEvent(QGraphicsSceneContextMenuEvent* event) override { event->ignore(); }

   private:
    /** Sets the draft if it is valid and changed. */
    void commit();
    void selectAll();

    const EditorContext& ctx_;
    Callbacks callbacks_;
    bool multiline_;
    bool valid_ = true;
    bool justFocused_ = false;  // a press that gave focus must not drop the select-all
    QSizeF size_;
  };

}  // namespace fluir::editor::diagram::shape

#endif
