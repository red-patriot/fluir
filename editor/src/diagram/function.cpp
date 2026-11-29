#include "editor/diagram/function.hpp"

#include <algorithm>
#include <iterator>
#include <memory>
#include <QGraphicsScene>
#include <QMenu>
#include <QPainter>
#include <string>
#include <utility>
#include <vector>

#include "editor/commands/add_parameter.hpp"
#include "editor/commands/add_return.hpp"
#include "editor/commands/rename.hpp"
#include "editor/commands/set_param_name.hpp"
#include "editor/commands/set_param_type.hpp"
#include "editor/commands/set_return_type.hpp"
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

    // Where the label of the given kind goes.
    Rect rectOf(const std::vector<FieldLabel>& labels, Field::Kind kind) {
      for (const FieldLabel& label : labels) {
        if (label.field.kind == kind) {
          return label.rect;
        }
      }
      return {};
    }

  }  // namespace

  Function::Function(fluir::ID id, FlowGraphLocation location, draw::Signature signature, const EditorContext& ctx) :
    FluirNode(ctx, nullptr),
    id_(id),
    location_(location),
    signature_(std::move(signature)),
    body_(new Scope(contentRect(frame(), ctx.layout.headerH()), this)),
    name_(new shape::LineEdit(
      {.get = [this] { return signature_.name; },
       .set =
         [this](std::string name) { ModuleScene::of(*this).execute(std::make_unique<Rename>(id_, std::move(name))); },
       .accepts = [](const std::string& text) { return isValidIdentifier(text); },
       .onClick = [this] { selectAlone(); }},
      FieldLook::Text,
      ctx_,
      *this)) {
    if (signature_.input) {
      for (const pt::FunctionParameter& param : signature_.input->parameters) {
        parameters_.push_back(makeParameter(param.id));
      }
    }
    if (hasReturn(signature_)) {
      return_ = makeReturn(signature_.output->ret->id);
    }
    init(ResizeAxes::XY);
    arrange();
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
    name_->refresh();
    for (Parameter* parameter : parameters_) {
      parameter->nameField().refresh();
      parameter->typeField().refresh();
    }
    if (return_ != nullptr) {
      return_->typeField().refresh();
    }
  }

  Parameter* Function::makeParameter(fluir::ID id) {
    // A removed parameter can still commit a draft, so the hooks check that it exists.
    shape::LineEditHooks name{
      .get =
        [this, id] {
          const pt::FunctionParameter* param = parameterWith(id);
          return param == nullptr ? std::string{} : param->name;
        },
      .set =
        [this, id](std::string text) {
          if (parameterWith(id) != nullptr) {
            ModuleScene::of(*this).execute(std::make_unique<SetParamName>(id_, id, std::move(text)));
          }
        },
      .accepts = [](const std::string& text) { return isValidIdentifier(text); },
      .onClick = [this] { selectAlone(); }};
    shape::ChoiceHooks type{
      .get =
        [this, id] {
          const pt::FunctionParameter* param = parameterWith(id);
          return param == nullptr ? std::string{} : param->typeName;
        },
      .set =
        [this, id](std::string text) {
          ModuleScene::of(*this).execute(std::make_unique<SetParamType>(id_, id, std::move(text)));
        },
      .onClick = [this] { selectAlone(); }};
    auto* parameter = new Parameter(signature_, id, frame(), std::move(name), std::move(type), ctx_, this);
    parameter->setZValue(SIGNATURE_Z);
    return parameter;
  }

  Return* Function::makeReturn(fluir::ID id) {
    shape::ChoiceHooks type{
      .get = [this] { return hasReturn(signature_) ? signature_.output->ret->typeName : std::string{}; },
      .set =
        [this](std::string text) {
          ModuleScene::of(*this).execute(std::make_unique<SetReturnType>(id_, std::move(text)));
        },
      .onClick = [this] { selectAlone(); }};
    auto* ret = new Return(signature_, id, frame(), std::move(type), ctx_, this);
    ret->setZValue(SIGNATURE_Z);
    return ret;
  }

  const pt::FunctionParameter* Function::parameterWith(fluir::ID id) const {
    if (!signature_.input) {
      return nullptr;
    }
    const auto& params = signature_.input->parameters;
    const auto param = std::ranges::find(params, id, &pt::FunctionParameter::id);
    return param == params.end() ? nullptr : &*param;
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
    arrange();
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
      const auto labels = draw::labels(signature_, parameter->id(), localRect(*parameter), ctx_.layout);
      parameter->nameField().place(trimOverlaps(rectOf(labels, Field::Kind::ParamName), *parameter));
      parameter->typeField().place(trimOverlaps(rectOf(labels, Field::Kind::ParamType), *parameter));
    }
    if (return_ != nullptr) {
      return_->place(draw::paramOrReturnRect(signature_, return_->id(), frame(), ctx_.layout));
      const auto labels = draw::labels(signature_, return_->id(), localRect(*return_), ctx_.layout);
      return_->typeField().place(trimOverlaps(rectOf(labels, Field::Kind::ReturnType), *return_));
    }
    const auto labels = draw::labels(signature_, frame(), ctx_.layout);
    name_->place(trimOverlaps(rectOf(labels, Field::Kind::Name), *this));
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
