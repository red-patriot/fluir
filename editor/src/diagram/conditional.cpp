#include "editor/diagram/conditional.hpp"

#include <algorithm>
#include <memory>
#include <QMenu>
#include <QPainter>
#include <utility>

#include "editor/commands/add_port.hpp"
#include "editor/core/scope_path.hpp"
#include "editor/diagram/branch_arrow.hpp"
#include "editor/diagram/conduit.hpp"
#include "editor/diagram/context_menu.hpp"
#include "editor/diagram/grid.hpp"
#include "editor/document/ids.hpp"
#include "editor/scene/item_style.hpp"
#include "editor/scene/module_scene.hpp"
#include "editor/view/graph_geometry.hpp"

namespace fluir::editor::diagram {
  namespace {

    // Ports paint over the shown branch.
    constexpr double PORT_Z = 1;

  }  // namespace

  Conditional::Conditional(
    fluir::ID id, FlowGraphLocation location, draw::Ports ports, const EditorContext& ctx, QGraphicsItem* parent) :
    FluirNode(ctx, parent), id_(id), location_(location), ports_(std::move(ports)) {
    const Rect content = contentRect(frame(), ctx.layout.headerH());
    then_ = new Scope(content, this);
    else_ = new Scope(content, this);
    else_->setVisible(false);
    for (const draw::PortRef ref : draw::portRefs(ports_)) {
      wallPorts_.push_back(makePort(ref));
    }
    new BranchArrow(ctx, *this);
    init(draw::resizePart(ports_));
  }

  void Conditional::show(draw::Ports ports, const FlowGraphLocation& location) {
    const auto isSamePort = [](const Port& item, const draw::Ports& in, draw::PortRef ref) {
      return item.ref().output == ref.output && item.innerId() == draw::portOf(in, ref)->innerId;
    };
    const std::vector<draw::PortRef> refs = draw::portRefs(ports);
    std::erase_if(wallPorts_, [&](Port* port) {
      if (std::ranges::any_of(refs, [&](draw::PortRef ref) { return isSamePort(*port, ports, ref); })) {
        return false;
      }
      deletePort(port);
      return true;
    });

    prepareGeometryChange();
    ports_ = std::move(ports);
    location_ = location;

    std::vector<Port*> ordered;
    for (const draw::PortRef ref : refs) {
      const auto kept = std::ranges::find_if(wallPorts_, [&](Port* port) { return isSamePort(*port, ports_, ref); });
      if (kept == wallPorts_.end()) {
        ordered.push_back(makePort(ref));
      } else {
        (*kept)->setRef(ref);
        ordered.push_back(*kept);
      }
    }
    wallPorts_ = std::move(ordered);
    redisplay();
  }

  Port* Conditional::makePort(draw::PortRef ref) {
    auto* port = new Port(ports_, ref, frame(), ctx_, this);
    port->setZValue(PORT_Z);
    return port;
  }

  void Conditional::deletePort(Port* port) {
    const auto onPort = [port](const Terminal* end) { return end->parentItem() == port; };
    for (const QGraphicsItem* scope :
         {parentItem(), static_cast<QGraphicsItem*>(then_), static_cast<QGraphicsItem*>(else_)}) {
      for (QGraphicsItem* child : scope->childItems()) {
        auto* conduit = dynamic_cast<Conduit*>(child);
        if (conduit && (onPort(conduit->source()) || std::ranges::any_of(conduit->sinks(), onPort))) {
          deleteConduit(conduit);
        }
      }
    }
    // The conditional owns it through a raw pointer: delete is how to remove it early
    delete port;
  }

  void Conditional::switchBranch() {
    then_->setVisible(!then_->isVisible());
    else_->setVisible(!else_->isVisible());
    update();
  }

  void Conditional::setPortY(draw::PortRef port, int y) {
    draw::portOf(ports_, port)->y = y;
    for (Port* wallPort : wallPorts_) {
      if (wallPort->ref() == port) {
        wallPort->place(portRect(port));
      }
    }
  }

  void Conditional::arrange() {
    const Rect content = contentRect(frame(), ctx_.layout.headerH());
    then_->setRect(content);
    else_->setRect(content);
    for (Port* port : wallPorts_) {
      port->place(portRect(port->ref()));
    }
  }

  Rect Conditional::portRect(draw::PortRef port) const { return draw::portRect(ports_, port, frame(), ctx_.layout); }

  void Conditional::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    const QRectF band(0, 0, boundingRect().width(), ctx_.layout.headerH());
    painter->fillRect(boundingRect(), style::color(ctx_.theme.background));
    painter->fillRect(band, style::color(draw::color(ports_, ctx_.theme)));
    painter->setPen(QPen(style::color(ctx_.theme.border), 0));
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(boundingRect());
    style::tag(*painter, band, else_->isVisible() ? draw::ELSE_TAG : draw::THEN_TAG, ctx_);
  }

  bool Conditional::addMenuEntries(QMenu& menu, QPointF local) {
    if (local.y() >= frame().y + ctx_.layout.headerH()) {
      return false;
    }
    for (const bool output : {false, true}) {
      addEntry(menu, output ? "Add output" : "Add input", [this, output] {
        ModuleScene& scene = ModuleScene::of(*this);
        const fluir::FullID conditionalID = fullIdOf(*this);
        fluir::FullID branchID = conditionalID;
        branchID.push_back(THEN_BRANCH_ID);
        const int height = location_.height;
        scene.execute(std::make_unique<AddPort>(
          conditionalID,
          output,
          pt::BlockPort{.innerId = editor::nextId(scene.tree(), branchID),
                        .y = clamp(height / 2, draw::portYLimits(height, scene.context().layout))}));
      });
    }
    return true;
  }

}  // namespace fluir::editor::diagram
