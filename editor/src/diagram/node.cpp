#include "editor/diagram/node.hpp"

#include <algorithm>
#include <functional>
#include <memory>
#include <QGraphicsScene>
#include <QGraphicsSceneContextMenuEvent>
#include <QMenu>
#include <utility>

#include "editor/commands/delete_element.hpp"
#include "editor/diagram/context_menu.hpp"
#include "editor/diagram/move_grip.hpp"
#include "editor/diagram/resize_grip.hpp"
#include "editor/diagram/scope.hpp"
#include "editor/diagram/selection_outline.hpp"
#include "editor/scene/module_scene.hpp"
#include "editor/view/draw/draw_utils.hpp"

namespace fluir::editor::diagram {

  FluirNode::FluirNode(const EditorContext& ctx, QGraphicsItem* parent) : QGraphicsItem(parent), ctx_(ctx) {
    setFlag(ItemIsSelectable);
  }

  void FluirNode::setLocation(const FlowGraphLocation& location) {
    prepareGeometryChange();
    storeLocation(location);
    place();
    arrange();
  }

  void FluirNode::redisplay() {
    place();
    arrange();
    update();
  }

  void FluirNode::selectAlone() {
    scene()->clearSelection();
    setSelected(true);
  }

  bool FluirNode::addMenuEntries(QMenu&, QPointF) { return true; }

  void FluirNode::contextMenuEvent(QGraphicsSceneContextMenuEvent* event) {
    auto menu = std::make_unique<QMenu>();
    if (!addMenuEntries(*menu, event->pos())) {
      event->ignore();
      return;
    }
    if (!menu->isEmpty()) {
      menu->addSeparator();
    }
    selectAlone();
    addEntry(
      *menu, "Delete", [this] { ModuleScene::of(*this).execute(std::make_unique<DeleteElement>(fullIdOf(*this))); });
    popUp(std::move(menu), event->screenPos());
  }

  QRectF FluirNode::boundingRect() const {
    const Rect local = frame();
    return {local.x, local.y, local.w, local.h};
  }

  void FluirNode::init(std::optional<ResizeAxes> axes) {
    moveGrip_ = new MoveGrip(ctx_, *this);
    if (axes) {
      resizeGrip_ = new ResizeGrip(*axes, ctx_, *this);
    }
    outline_ = new SelectionOutline(ctx_, *this);
    place();
  }

  QVariant FluirNode::itemChange(GraphicsItemChange change, const QVariant& value) {
    if (change == ItemSelectedHasChanged && outline_ != nullptr) {
      outline_->setVisible(isSelected());
    }
    return QGraphicsItem::itemChange(change, value);
  }

  Rect FluirNode::frame() const {
    const double unit = ctx_.layout.unitPx;
    return {0, 0, location().width * unit, location().height * unit};
  }

  Rect FluirNode::trimOverlaps(const Rect& rect, const QGraphicsItem& parent) const {
    const Rect node = moveGrip(frame(), ctx_.layout.unitPx);
    const QRectF mapped = parent.mapRectFromItem(this, QRectF(node.x, node.y, node.w, node.h));
    const Rect grip{mapped.x(), mapped.y(), mapped.width(), mapped.height()};
    if (!intersect(rect, grip)) {
      return rect;
    }
    return {rect.x, rect.y, std::max(0.0, grip.x - rect.x), rect.h};
  }

  void FluirNode::place() {
    const double unit = ctx_.layout.unitPx;
    setPos(location().x * unit, location().y * unit);
    setZValue(location().z);
    moveGrip_->place(frame());
    outline_->place(frame());
    if (resizeGrip_ != nullptr) {
      resizeGrip_->place(frame());
    }
  }

  fluir::FullID fullIdOf(const FluirNode& node) {
    const auto* scope = dynamic_cast<const Scope*>(node.parentItem());
    fluir::FullID path = scope == nullptr ? fluir::FullID{} : pathOf(*scope);
    path.push_back(node.id());
    return path;
  }

}  // namespace fluir::editor::diagram
