#include "editor/diagram/shape/text_field.hpp"

#include <QGraphicsSceneMouseEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QTextCursor>
#include <QTextDocument>
#include <utility>

#include "editor/scene/item_style.hpp"

namespace fluir::editor::diagram::shape {
  TextField::TextField(
    Callbacks callbacks, bool multiline, FieldLook look, const EditorContext& ctx, QGraphicsItem& parent) :
    QGraphicsTextItem(&parent), ctx_(ctx), callbacks_(std::move(callbacks)), multiline_(multiline) {
    setFlag(ItemClipsToShape);
    setTextInteractionFlags(Qt::TextEditorInteraction);
    setDefaultTextColor(style::color(ctx_.theme.text));
    setFont(style::font(look));
    refresh();
    connect(document(), &QTextDocument::contentsChanged, this, [this] {
      valid_ = !hasFocus() || !callbacks_.accepts || callbacks_.accepts(toPlainText().toStdString());
      update();
    });
  }

  void TextField::refresh() {
    if (hasFocus()) {
      return;  // Preserve the active draft
    }
    setPlainText(QString::fromStdString(callbacks_.display ? callbacks_.display() : callbacks_.get()));
  }

  void TextField::place(const Rect& rect) {
    prepareGeometryChange();
    size_ = {rect.w, rect.h};
    setPos(rect.x, rect.y);
    if (multiline_) {
      setTextWidth(rect.w);
    }
  }

  QPainterPath TextField::shape() const {
    QPainterPath path;
    path.addRect(boundingRect());
    return path;
  }

  void TextField::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) {
    painter->fillRect(boundingRect(), style::color(ctx_.theme.textOverlay));
    QGraphicsTextItem::paint(painter, option, widget);
    if (!valid_) {
      painter->setPen(QPen(style::color(ctx_.theme.error), 0));
      painter->setBrush(Qt::NoBrush);
      painter->drawRect(boundingRect());
    }
  }

  void TextField::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    if (callbacks_.onClick) {
      callbacks_.onClick();
    }
    QGraphicsTextItem::mousePressEvent(event);
    if (justFocused_) {
      selectAll();
    }
  }

  void TextField::mouseReleaseEvent(QGraphicsSceneMouseEvent* event) {
    if (justFocused_) {
      justFocused_ = false;
      event->accept();
      return;
    }
    QGraphicsTextItem::mouseReleaseEvent(event);
  }

  void TextField::keyPressEvent(QKeyEvent* event) {
    const bool enter = event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter;
    if (enter && !(multiline_ && event->modifiers() & Qt::ShiftModifier)) {
      if (valid_) {
        clearFocus();
      }
    } else if (event->key() == Qt::Key_Escape) {
      setPlainText(QString::fromStdString(callbacks_.get()));  // no commit if unchanged
      clearFocus();
    } else {
      QGraphicsTextItem::keyPressEvent(event);
    }
  }

  void TextField::focusInEvent(QFocusEvent* event) {
    setPlainText(QString::fromStdString(callbacks_.get()));
    QGraphicsTextItem::focusInEvent(event);
    selectAll();
    justFocused_ = true;
  }

  void TextField::focusOutEvent(QFocusEvent* event) {
    commit();
    QTextCursor cursor = textCursor();
    cursor.clearSelection();
    setTextCursor(cursor);
    justFocused_ = false;
    QGraphicsTextItem::focusOutEvent(event);
    refresh();
  }

  void TextField::commit() {
    std::string draft = toPlainText().toStdString();
    if (valid_ && draft != callbacks_.get()) {
      callbacks_.set(std::move(draft));
    }
  }

  void TextField::selectAll() {
    QTextCursor cursor = textCursor();
    cursor.select(QTextCursor::Document);
    setTextCursor(cursor);
  }
}  // namespace fluir::editor::diagram::shape
