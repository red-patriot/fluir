#include "editor/diagram/constant.hpp"

#include <memory>
#include <QPainter>
#include <string>
#include <utility>
#include <variant>

#include "editor/commands/set_constant_value.hpp"
#include "editor/core/literal_text.hpp"
#include "editor/diagram/terminal.hpp"
#include "editor/scene/item_style.hpp"
#include "editor/scene/module_scene.hpp"
#include "editor/view/draw/constant.hpp"

namespace fluir::editor::diagram {

  Constant::Constant(pt::Constant data, const EditorContext& ctx, QGraphicsItem* parent) :
    FluirNode(ctx, parent),
    data_(std::move(data)),
    terminals_(addTerminals(*this, draw::anchors(data_, frame(), ctx.layout), ctx)),
    field_(addField()) {
    init(draw::resizePart(data_));
    arrange();
  }

  std::variant<shape::Toggle*, shape::LineEdit*, shape::TextEdit*> Constant::addField() {
    const auto set = [this](std::string value) {
      ModuleScene::of(*this).execute(std::make_unique<SetConstantValue>(fullIdOf(*this), std::move(value)));
    };
    if (data_.typeTag == pt::Constant::BOOL) {
      return new shape::Toggle({.get = [this] { return data_.value == "true"; },
                                .set = [set](bool value) { set(value ? "true" : "false"); },
                                .onClick = [this] { selectAlone(); }},
                               ctx_,
                               *this);
    }
    if (data_.typeTag == pt::Constant::STR) {
      return new shape::TextEdit({.get = [this] { return data_.value; },
                                  .set = set,
                                  .accepts = [this](const std::string& text) { return isValid(data_.typeTag, text); },
                                  .onClick = [this] { selectAlone(); }},
                                 FieldLook::Text,
                                 ctx_,
                                 *this);
    }
    return new shape::LineEdit({.get = [this] { return data_.value; },
                                .set = set,
                                .accepts = [this](const std::string& text) { return isValid(data_.typeTag, text); },
                                .display = [this] { return renderLiteral(data_); },
                                .onClick = [this] { selectAlone(); }},
                               FieldLook::Text,
                               ctx_,
                               *this);
  }

  void Constant::show(const pt::Constant& data) {
    prepareGeometryChange();
    data_ = data;
    redisplay();
    std::visit([](auto* field) { field->refresh(); }, field_);
  }

  Limits<Vec2i> Constant::sizeLimits() const { return draw::sizeLimits(data_); }

  void Constant::arrange() {
    moveTerminals(terminals_, draw::anchors(data_, frame(), ctx_.layout));
    Rect rect;
    if (data_.typeTag == pt::Constant::BOOL) {
      rect = draw::boolToggleRect(frame(), ctx_.layout);
    } else if (data_.typeTag == pt::Constant::STR) {
      rect = textBelowHeader(frame(), ctx_.layout);
    } else {
      rect = splitLabel(frame(), literalTypeName(data_), ctx_.layout).text;
    }
    std::visit([&](auto* field) { field->place(trimOverlaps(rect, *this)); }, field_);
  }

  void Constant::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    style::shell(*painter, boundingRect(), draw::color(data_, ctx_.theme), ctx_);
    if (data_.typeTag != pt::Constant::BOOL) {
      std::string name{literalTypeName(data_)};
      // TODO: Don't hardcode the label position here
      auto boundRect = boundingRect();
      if (data_.typeTag == pt::Constant::STR) {
        boundRect.setHeight(ctx_.layout.headerH());
      }
      style::tag(*painter, boundRect, name, ctx_);
    }
  }

}  // namespace fluir::editor::diagram
