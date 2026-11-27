#ifndef FLUIR_EDITOR_DIAGRAM_SHAPE_CHOICE_HPP
#define FLUIR_EDITOR_DIAGRAM_SHAPE_CHOICE_HPP

#include <functional>
#include <QFont>
#include <QGraphicsItem>
#include <QRectF>
#include <QString>
#include <string>
#include <vector>

#include "editor/core/editor_context.hpp"
#include "editor/core/geometry.hpp"
#include "editor/view/draw/draw_utils.hpp"

namespace fluir::editor::diagram::shape {

  struct ChoiceHooks {
    std::function<std::string()> get;     /**< Gets the current value */
    std::function<void(std::string)> set; /**< Sets a new value */
    std::function<void()> onClick = {};   /**< Called on a click */
  };

  /** One choice of a fixed set of values. */
  class Choice : public QGraphicsItem {
   public:
    Choice(ChoiceHooks hooks,
           std::vector<std::string> options,
           FieldLook look,
           const EditorContext& ctx,
           QGraphicsItem& parent);

    /** The value it shows. */
    const QString& text() const { return text_; }
    /** The font it shows its value in. */
    QFont font() const;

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
    ChoiceHooks hooks_;
    std::vector<std::string> options_;
    FieldLook look_;
    QRectF rect_;
    QString text_;
  };

}  // namespace fluir::editor::diagram::shape

#endif
