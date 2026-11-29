#include "editor/diagram/conditional.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <QGraphicsScene>
#include <QMenu>
#include <QPainter>
#include <utility>

#include "editor/commands/add_port.hpp"
#include "editor/diagram/branch_arrow.hpp"
#include "editor/diagram/conduit.hpp"
#include "editor/diagram/context_menu.hpp"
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

  draw::PortRef Conditional::addPort(bool output, pt::BlockPort data) {
    side(output).push_back(data);
    const draw::PortRef ref{.output = output, .index = output ? ports_.outputs.size() - 1 : ports_.inputs.size()};
    wallPorts_.push_back(makePort(ref));
    settlePorts();
    return ref;
  }

  Conditional::RemovedPort Conditional::removePort(draw::PortRef ref) {
    // Inputs start after the condition.
    const auto at = static_cast<std::ptrdiff_t>(ref.output ? ref.index : ref.index - 1);
    pt::BlockPorts& ports = side(ref.output);
    RemovedPort removed{.item = nullptr, .data = ports[static_cast<std::size_t>(at)], .ref = ref};
    ports.erase(std::next(ports.begin(), at));
    const auto item = std::ranges::find(wallPorts_, ref, &Port::ref);
    removed.item.reset(*item);
    wallPorts_.erase(item);
    removed.item->setParentItem(nullptr);
    scene()->removeItem(removed.item.get());
    shiftPorts(ref.output, ref.index + 1, -1);
    settlePorts();
    return removed;
  }

  void Conditional::restorePort(RemovedPort removed) {
    const auto at = static_cast<std::ptrdiff_t>(removed.ref.output ? removed.ref.index : removed.ref.index - 1);
    pt::BlockPorts& ports = side(removed.ref.output);
    shiftPorts(removed.ref.output, removed.ref.index, 1);
    ports.insert(std::next(ports.begin(), at), removed.data);
    removed.item->setRef(removed.ref);
    wallPorts_.push_back(removed.item.get());
    removed.item.release()->setParentItem(this);
    settlePorts();
  }

  void Conditional::shiftPorts(bool output, std::size_t from, int by) {
    for (Port* port : wallPorts_) {
      if (port->ref().output == output && port->ref().index >= from) {
        port->setRef({.output = output, .index = static_cast<std::size_t>(static_cast<int>(port->ref().index) + by)});
      }
    }
  }

  void Conditional::settlePorts() {
    std::ranges::sort(
      wallPorts_, {}, [](const Port* port) { return std::pair{port->ref().output, port->ref().index}; });
    for (Port* port : wallPorts_) {
      port->place(portRect(port->ref()));
    }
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
        ModuleScene::of(*this).undoStack().push(new AddPort(*this, output));
      });
    }
    return true;
  }

}  // namespace fluir::editor::diagram
