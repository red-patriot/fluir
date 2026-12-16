#include "editor/diagram/call.hpp"

#include <cstddef>
#include <memory>
#include <QPainter>
#include <string>
#include <utility>

#include "editor/commands/set_call_arg_name.hpp"
#include "editor/commands/set_call_target.hpp"
#include "editor/core/identifier.hpp"
#include "editor/diagram/terminal.hpp"
#include "editor/scene/item_style.hpp"
#include "editor/scene/module_scene.hpp"
#include "editor/view/draw/call.hpp"

namespace fluir::editor::diagram {
  Call::Call(pt::Call data, const EditorContext& ctx, QGraphicsItem* parent) :
    FluirNode(ctx, parent),
    data_(std::move(data)),
    terminals_(addTerminals(*this, draw::anchors(data_, frame(), ctx.layout), ctx)) {
    addFields();
    init(draw::resizePart(data_));
    arrange();
  }

  void Call::addFields() {
    const auto field = [this](shape::LineEditHooks hooks) {
      hooks.accepts = [](const std::string& text) { return isValidQualifiedIdentifier(text); };
      hooks.onClick = [this] { selectAlone(); };
      return new shape::LineEdit(std::move(hooks), FieldLook::Text, ctx_, *this);
    };
    target_ =
      field({.get = [this] { return data_.target; },
             .set =
               [this](std::string target) {
                 ModuleScene::of(*this).execute(std::make_unique<SetCallTarget>(fullIdOf(*this), std::move(target)));
               }});
    for (std::size_t i = 0; i < data_.arguments.size(); ++i) {
      args_.push_back(field({.get = [this, i] { return data_.arguments[i].name; },
                             .set =
                               [this, i](std::string name) {
                                 ModuleScene::of(*this).execute(std::make_unique<SetCallArgName>(
                                   fullIdOf(*this), static_cast<int>(i), std::move(name)));
                               }}));
    }
  }

  void Call::show(const pt::Call& data) {
    prepareGeometryChange();
    data_ = data;
    redisplay();
    target_->refresh();
    for (shape::LineEdit* arg : args_) {
      arg->refresh();
    }
  }

  Limits<Vec2i> Call::sizeLimits() const { return draw::sizeLimits(data_); }

  void Call::arrange() {
    moveTerminals(terminals_, draw::anchors(data_, frame(), ctx_.layout));
    target_->place(trimOverlaps(draw::headerRect(frame(), ctx_.layout), *this));
    for (std::size_t row = 0; row < args_.size(); ++row) {
      args_[row]->place(trimOverlaps(draw::callRowRect(frame(), row, ctx_.layout), *this));
    }
  }

  void Call::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    style::shell(*painter, boundingRect(), draw::color(data_, ctx_.theme), ctx_);
  }
}  // namespace fluir::editor::diagram
