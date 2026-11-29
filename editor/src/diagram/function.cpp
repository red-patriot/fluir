#include "editor/diagram/function.hpp"

#include <algorithm>
#include <iterator>
#include <QGraphicsScene>
#include <QMenu>
#include <QPainter>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "editor/commands/add_parameter.hpp"
#include "editor/commands/add_return.hpp"
#include "editor/core/choices.hpp"
#include "editor/core/identifier.hpp"
#include "editor/diagram/conduit.hpp"
#include "editor/diagram/context_menu.hpp"
#include "editor/diagram/parameter.hpp"
#include "editor/diagram/return.hpp"
#include "editor/scene/item_style.hpp"
#include "editor/scene/module_scene.hpp"
#include "editor/view/graph_geometry.hpp"

namespace fluir::editor::diagram {
  namespace {

    // Parameters and the return paint under the body's nodes.
    constexpr double SIGNATURE_Z = -1;

    Rect localRect(const QGraphicsItem& item) {
      return {0, 0, item.boundingRect().width(), item.boundingRect().height()};
    }

    // Takes `part` out of its function and the scene, for its taker to own.
    void takeOut(QGraphicsItem& part) {
      QGraphicsScene* scene = part.scene();
      part.setParentItem(nullptr);
      if (scene) {
        scene->removeItem(&part);
      }
    }

    bool hasReturn(const draw::Signature& signature) { return signature.output && signature.output->ret; }

    // The parameter at position `index`, if any.
    template <typename Signature>
    auto* parameterAt(Signature& signature, int index) {
      using Param = std::conditional_t<std::is_const_v<Signature>, const pt::FunctionParameter, pt::FunctionParameter>;
      if (!signature.input || index < 0 || index >= static_cast<int>(signature.input->parameters.size())) {
        return static_cast<Param*>(nullptr);
      }
      return &signature.input->parameters[static_cast<std::size_t>(index)];
    }

  }  // namespace

  Function::Function(fluir::ID id, FlowGraphLocation location, draw::Signature signature, const EditorContext& ctx) :
    FluirNode(ctx, nullptr),
    id_(id),
    location_(location),
    signature_(std::move(signature)),
    body_(new Scope(contentRect(frame(), ctx.layout.headerH()), this)) {
    addFields(draw::labels(signature_, frame(), ctx.layout), *this);
    if (signature_.input) {
      for (const pt::FunctionParameter& param : signature_.input->parameters) {
        parameters_.push_back(makeParameter(param.id));
      }
    }
    if (hasReturn(signature_)) {
      return_ = makeReturn(signature_.output->ret->id);
    }
    init(ResizeAxes::XY);
  }

  void Function::show(draw::Signature signature, const FlowGraphLocation& location) {
    std::erase_if(parameters_, [&](Parameter* parameter) {
      if (signature.input &&
          std::ranges::contains(signature.input->parameters, parameter->id(), &pt::FunctionParameter::id)) {
        return false;
      }
      deletePart(parameter);
      return true;
    });
    if (return_ != nullptr && !(hasReturn(signature) && signature.output->ret->id == return_->id())) {
      deletePart(return_);
      return_ = nullptr;
    }

    prepareGeometryChange();
    signature_ = std::move(signature);
    location_ = location;

    std::vector<Parameter*> ordered;
    if (signature_.input) {
      for (const pt::FunctionParameter& param : signature_.input->parameters) {
        const auto kept = std::ranges::find(parameters_, param.id, &Parameter::id);
        ordered.push_back(kept != parameters_.end() ? *kept : makeParameter(param.id));
      }
    }
    parameters_ = std::move(ordered);
    if (return_ == nullptr && hasReturn(signature_)) {
      return_ = makeReturn(signature_.output->ret->id);
    }
    redisplay();
  }

  Parameter* Function::makeParameter(fluir::ID id) {
    auto* parameter = new Parameter(signature_, id, frame(), ctx_, this);
    parameter->setZValue(SIGNATURE_Z);
    addParameterFields(*parameter);
    return parameter;
  }

  Return* Function::makeReturn(fluir::ID id) {
    auto* ret = new Return(signature_, id, frame(), ctx_, this);
    ret->setZValue(SIGNATURE_Z);
    addFields(draw::labels(signature_, id, localRect(*ret), ctx_.layout), *ret);
    return ret;
  }

  void Function::deletePart(QGraphicsItem* part) {
    const auto onPart = [part](const Terminal* end) { return end->parentItem() == part; };
    for (QGraphicsItem* child : body_->childItems()) {
      auto* conduit = dynamic_cast<Conduit*>(child);
      if (conduit && (onPart(conduit->source()) || std::ranges::any_of(conduit->sinks(), onPart))) {
        deleteConduit(conduit);
      }
    }
    // The function owns it through a raw pointer: delete is how to remove it early
    delete part;
  }

  void Function::addParameter(pt::FunctionParameter data) {
    if (!signature_.input) {
      signature_.input.emplace();
    }
    signature_.input->parameters.push_back(data);
    parameters_.push_back(makeParameter(data.id));
    arrange();
  }

  Function::RemovedParameter Function::removeParameter(fluir::ID id) {
    std::vector<pt::FunctionParameter>& params = signature_.input->parameters;
    const auto data = std::ranges::find(params, id, &pt::FunctionParameter::id);
    RemovedParameter removed{
      .item = nullptr, .data = *data, .position = static_cast<std::size_t>(std::distance(params.begin(), data))};
    params.erase(data);
    const auto item = std::ranges::find(parameters_, id, &Parameter::id);
    removed.item.reset(*item);
    parameters_.erase(item);
    takeOut(*removed.item);
    arrange();
    return removed;
  }

  void Function::restoreParameter(RemovedParameter removed) {
    if (!signature_.input) {
      signature_.input.emplace();
    }
    std::vector<pt::FunctionParameter>& params = signature_.input->parameters;
    params.insert(std::next(params.begin(), static_cast<std::ptrdiff_t>(removed.position)), removed.data);
    parameters_.push_back(removed.item.get());
    removed.item.release()->setParentItem(this);
    arrange();
  }

  void Function::addParameterFields(Parameter& parameter) {
    const fluir::ID id = parameter.id();
    addFields(draw::labels(signature_, id, localRect(parameter), ctx_.layout), parameter, [this, id](Field labelled) {
      // A removed parameter's position is past the end, so its fields name no parameter.
      return [this, id, kind = labelled.kind] {
        static const std::vector<pt::FunctionParameter> NONE;
        const std::vector<pt::FunctionParameter>& params = signature_.input ? signature_.input->parameters : NONE;
        return Field{kind,
                     static_cast<int>(std::ranges::find(params, id, &pt::FunctionParameter::id) - params.begin())};
      };
    });
  }

  void Function::dropEmptyInput() {
    if (signature_.input && signature_.input->parameters.empty()) {
      signature_.input.reset();
    }
  }

  void Function::addReturn(pt::FunctionReturn data) {
    if (!signature_.output) {
      signature_.output.emplace();
    }
    signature_.output->ret = data;
    return_ = makeReturn(data.id);
  }

  Function::RemovedReturn Function::removeReturn() {
    RemovedReturn removed{.item = std::unique_ptr<Return>(return_), .data = *signature_.output->ret};
    signature_.output->ret.reset();
    return_ = nullptr;
    takeOut(*removed.item);
    return removed;
  }

  void Function::restoreReturn(RemovedReturn removed) {
    if (!signature_.output) {
      signature_.output.emplace();
    }
    signature_.output->ret = removed.data;
    return_ = removed.item.get();
    removed.item.release()->setParentItem(this);
  }

  void Function::dropEmptyOutput() {
    if (signature_.output && !signature_.output->ret) {
      signature_.output.reset();
    }
  }

  void Function::arrange() {
    body_->setRect(contentRect(frame(), ctx_.layout.headerH()));
    for (Parameter* parameter : parameters_) {
      parameter->place(draw::paramOrReturnRect(signature_, parameter->id(), frame(), ctx_.layout));
      placeFields(draw::labels(signature_, parameter->id(), localRect(*parameter), ctx_.layout));
    }
    if (return_ != nullptr) {
      return_->place(draw::paramOrReturnRect(signature_, return_->id(), frame(), ctx_.layout));
      placeFields(draw::labels(signature_, return_->id(), localRect(*return_), ctx_.layout));
    }
    placeFields(draw::labels(signature_, frame(), ctx_.layout));
  }

  std::string Function::text(Field field) const {
    switch (field.kind) {
      case Field::Kind::Name:
        return signature_.name;
      case Field::Kind::ParamName:
      case Field::Kind::ParamType:
        {
          const pt::FunctionParameter* param = parameterAt(signature_, field.index);
          return param == nullptr ? "" : field.kind == Field::Kind::ParamName ? param->name : param->typeName;
        }
      case Field::Kind::ReturnType:
        return hasReturn(signature_) ? signature_.output->ret->typeName : "";
      default:
        return "";
    }
  }

  bool Function::accepts(Field field, std::string_view text) const {
    switch (field.kind) {
      case Field::Kind::Name:
        return isValidIdentifier(text);
      case Field::Kind::ParamName:
        return parameterAt(signature_, field.index) != nullptr && isValidIdentifier(text);
      case Field::Kind::ParamType:
        return parameterAt(signature_, field.index) != nullptr && std::ranges::contains(builtinTypes(), text);
      case Field::Kind::ReturnType:
        return hasReturn(signature_) && std::ranges::contains(builtinTypes(), text);
      default:
        return false;
    }
  }

  std::vector<std::string> Function::choices(Field field) const {
    const bool type = field.kind == Field::Kind::ParamType || field.kind == Field::Kind::ReturnType;
    return type ? builtinTypes() : std::vector<std::string>{};
  }

  void Function::write(Field field, std::string_view text) {
    switch (field.kind) {
      case Field::Kind::Name:
        signature_.name = text;
        break;
      case Field::Kind::ParamName:
        parameterAt(signature_, field.index)->name = text;
        break;
      case Field::Kind::ParamType:
        parameterAt(signature_, field.index)->typeName = text;
        break;
      default:
        signature_.output->ret->typeName = text;
        break;
    }
  }

  bool Function::addMenuEntries(QMenu& menu, QPointF local) {
    if (local.y() >= frame().y + ctx_.layout.headerH()) {
      return false;
    }
    addEntry(menu, "Add parameter", [this] { ModuleScene::of(*this).undoStack().push(new AddParameter(*this)); });
    addEntry(menu, "Add return", [this] {
      ModuleScene::of(*this).undoStack().push(new AddReturn(*this));
    })->setEnabled(!hasReturn(signature_));
    return true;
  }

  void Function::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    const QRectF band(0, 0, boundingRect().width(), ctx_.layout.headerH());
    painter->fillRect(boundingRect(), style::color(ctx_.theme.background));
    painter->fillRect(band, style::color(draw::color(signature_, ctx_.theme)));
    painter->setPen(QPen(style::color(ctx_.theme.border), 0));
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(boundingRect());
    style::tag(*painter, band, draw::FN_TAG, ctx_);
  }

}  // namespace fluir::editor::diagram
