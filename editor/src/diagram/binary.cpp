#include "editor/diagram/binary.hpp"

#include <memory>
#include <QPainter>
#include <string>
#include <utility>

#include "editor/commands/set_operator.hpp"
#include "editor/core/choices.hpp"
#include "editor/diagram/terminal.hpp"
#include "editor/scene/item_style.hpp"
#include "editor/scene/module_scene.hpp"
#include "editor/view/draw/binary.hpp"

namespace fluir::editor::diagram {

  Binary::Binary(pt::Binary data, const EditorContext& ctx, QGraphicsItem* parent) :
    FluirNode(ctx, parent),
    data_(std::move(data)),
    terminals_(addTerminals(*this, draw::anchors(data_, frame(), ctx.layout), ctx)),
    operator_(new shape::Choice({.get = [this] { return std::string{stringify(data_.op)}; },
                                 .set =
                                   [this](const std::string& text) {
                                     ModuleScene::of(*this).execute(
                                       std::make_unique<SetOperator>(fullIdOf(*this), *operatorNamed(text)));
                                   },
                                 .onClick = [this] { selectAlone(); }},
                                binaryOperators(),
                                FieldLook::Text,
                                ctx,
                                *this)) {
    init(draw::resizePart(data_));
    arrange();
  }

  void Binary::show(const pt::Binary& data) {
    prepareGeometryChange();
    data_ = data;
    redisplay();
    operator_->refresh();
  }

  Limits<Vec2i> Binary::sizeLimits() const { return draw::sizeLimits(data_); }

  void Binary::arrange() {
    moveTerminals(terminals_, draw::anchors(data_, frame(), ctx_.layout));
    operator_->place(trimOverlaps(frame(), *this));
  }

  void Binary::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    style::shell(*painter, boundingRect(), draw::color(data_, ctx_.theme), ctx_);
  }

}  // namespace fluir::editor::diagram
