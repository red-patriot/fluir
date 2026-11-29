#include "editor/diagram/add.hpp"

#include <memory>
#include <variant>

#include "editor/commands/add_element.hpp"
#include "editor/diagram/node.hpp"
#include "editor/document/ids.hpp"
#include "editor/view/draw/binary.hpp"
#include "editor/view/draw/call.hpp"
#include "editor/view/draw/comment.hpp"
#include "editor/view/draw/conditional.hpp"
#include "editor/view/draw/constant.hpp"
#include "editor/view/draw/function.hpp"
#include "editor/view/draw/unary.hpp"
#include "fluir/util/overloaded.hpp"

namespace fluir::editor::diagram {
  namespace {

    Vec2i defaultSize(const pt::Node& node) {
      return std::visit(
        util::Overloaded{
          [](const pt::Conditional& n) {
            return draw::defaultSize(draw::Ports{.condition = n.condition, .inputs = n.inputs, .outputs = n.outputs});
          },
          [](const auto& n) { return draw::defaultSize(n); },
        },
        node);
    }

    Vec2i defaultSize(const pt::Declaration& decl) {
      return std::visit(
        util::Overloaded{
          [](const pt::FunctionDecl& fn) {
            return draw::defaultSize(draw::Signature{.name = fn.name, .input = fn.input, .output = fn.output});
          },
          [](const pt::Comment& c) { return draw::defaultSize(c); },
        },
        decl);
    }

    template <typename Proto>
    Proto placed(Proto prototype, fluir::ID id, Vec2i position, int z) {
      const Vec2i size = defaultSize(prototype);
      std::visit(
        [&](auto& n) {
          n.id = id;
          n.location = {.x = position.x, .y = position.y, .z = z, .width = size.x, .height = size.y};
        },
        prototype);
      return prototype;
    }

  }  // namespace

  void addNode(Scope& scope, const pt::Node& prototype, Vec2i position) {
    ModuleScene& scene = ModuleScene::of(scope);
    const fluir::FullID path = pathOf(scope);
    const auto& container = static_cast<const FluirNode&>(*scope.parentItem());
    const fluir::ID id = fluir::editor::nextId(scene.tree(), path);
    scene.execute(std::make_unique<AddElement>(path, placed(prototype, id, position, container.location().z + 1)));
  }

  void addDeclaration(ModuleScene& scene, const pt::Declaration& prototype, Vec2i position) {
    const fluir::ID id = fluir::editor::nextId(scene.tree(), {});
    scene.execute(std::make_unique<AddElement>(placed(prototype, id, position, 0)));
  }

}  // namespace fluir::editor::diagram
