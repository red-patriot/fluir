#include "editor/diagram/shape/toggle.hpp"

#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <utility>

#include "editor/scene/item_style.hpp"

namespace fluir::editor::diagram::shape {

  Toggle::Toggle(ToggleHooks hooks, const EditorContext& ctx, QGraphicsItem& parent) :
    QGraphicsItem(&parent), ctx_(ctx), hooks_(std::move(hooks)) {
    refresh();
  }

  void Toggle::refresh() {
    value_ = hooks_.get();
    update();
  }

  void Toggle::place(const Rect& rect) {
    prepareGeometryChange();
    rect_ = style::rect(rect);
  }

  void Toggle::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    style::icon(*painter, value_ ? ":/images/true.svg" : ":/images/false.svg", rect_, ctx_.theme.border);
  }

  void Toggle::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
      event->ignore();
      return;
    }
    if (hooks_.onClick) {
      hooks_.onClick();
    }
    hooks_.set(!hooks_.get());
  }

}  // namespace fluir::editor::diagram::shape
