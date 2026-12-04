#include "editor/diagram/shape/choice.hpp"

#include <memory>
#include <QGraphicsSceneMouseEvent>
#include <QMenu>
#include <QPainter>
#include <utility>

#include "editor/diagram/context_menu.hpp"
#include "editor/scene/item_style.hpp"

namespace fluir::editor::diagram::shape {

  Choice::Choice(ChoiceHooks hooks,
                 std::vector<std::string> options,
                 FieldLook look,
                 const EditorContext& ctx,
                 QGraphicsItem& parent) :
    QGraphicsItem(&parent), ctx_(ctx), hooks_(std::move(hooks)), options_(std::move(options)), look_(look) {
    refresh();
  }

  QFont Choice::font() const { return style::font(look_); }

  void Choice::refresh() {
    text_ = QString::fromStdString(hooks_.get());
    update();
  }

  void Choice::place(const Rect& rect) {
    prepareGeometryChange();
    rect_ = style::rect(rect);
  }

  void Choice::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    const double pad = ctx_.layout.textPad;
    painter->setClipRect(rect_);
    painter->setFont(font());
    painter->setPen(style::color(ctx_.theme.text));
    painter->drawText(rect_.adjusted(pad, pad, -pad, -pad), style::alignment(look_), text_);
  }

  void Choice::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
      event->ignore();
      return;
    }
    if (hooks_.onClick) {
      hooks_.onClick();
    }
    auto menu = std::make_unique<QMenu>();
    for (const std::string& option : options_) {
      addEntry(*menu, QString::fromStdString(option), [hooks = hooks_, option] {
        if (option != hooks.get()) {
          hooks.set(option);
        }
      });
    }
    popUp(std::move(menu), event->screenPos());
  }

}  // namespace fluir::editor::diagram::shape
