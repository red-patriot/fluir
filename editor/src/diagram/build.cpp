#include "editor/diagram/build.hpp"

#include <algorithm>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include "editor/diagram/binary.hpp"
#include "editor/diagram/call.hpp"
#include "editor/diagram/comment.hpp"
#include "editor/diagram/conditional.hpp"
#include "editor/diagram/conduit.hpp"
#include "editor/diagram/constant.hpp"
#include "editor/diagram/endpoints.hpp"
#include "editor/diagram/function.hpp"
#include "editor/diagram/terminal.hpp"
#include "editor/diagram/unary.hpp"
#include "fluir/util/overloaded.hpp"

namespace fluir::editor::diagram {
  namespace {

    template <typename Variant>
    std::vector<const Variant*> stackOrder(const std::unordered_map<fluir::ID, Variant>& items) {
      std::vector<const Variant*> out;
      for (const auto& entry : items) {
        out.push_back(&entry.second);
      }
      std::ranges::sort(out, {}, [](const Variant* item) {
        return std::visit([](const auto& n) { return std::pair{n.location.z, n.id}; }, *item);
      });
      return out;
    }

    class Builder {
     public:
      explicit Builder(const EditorContext& ctx) : ctx_(ctx) { }

      /** The built declaration, or null if its contents do not wire up. */
      FluirNode* declaration(const pt::Declaration& decl, ModuleScene& scene) {
        return std::visit(fluir::util::Overloaded{
                            [&](const pt::FunctionDecl& fn) -> FluirNode* { return function(fn, scene); },
                            [&](const pt::Comment& c) -> FluirNode* {
                              auto* item = new Comment(c, ctx_, nullptr);
                              scene.addItem(item);
                              return item;
                            },
                          },
                          decl);
      }

      /** The built node, or null if it or its contents do not wire up. */
      FluirNode* node(const pt::Node& node, Endpoints& endpoints, QGraphicsItem& scope) {
        const auto leaf = [&](FluirNode* item) {
          return endpoints.add(item->id(), terminalsOf(*item)) ? item : nullptr;
        };
        return std::visit(fluir::util::Overloaded{
                            [&](const pt::Constant& n) { return leaf(new Constant(n, ctx_, &scope)); },
                            [&](const pt::Binary& n) { return leaf(new Binary(n, ctx_, &scope)); },
                            [&](const pt::Unary& n) { return leaf(new Unary(n, ctx_, &scope)); },
                            [&](const pt::Call& n) { return leaf(new Call(n, ctx_, &scope)); },
                            [&](const pt::Comment& n) { return leaf(new Comment(n, ctx_, &scope)); },
                            [&](const pt::Conditional& n) { return conditional(n, endpoints, scope); },
                          },
                          node);
      }

     private:
      /** The built function, or null if its contents do not wire up. */
      Function* function(const pt::FunctionDecl& fn, ModuleScene& scene) {
        auto* item = new Function(fn.id, fn.location, {.name = fn.name, .input = fn.input, .output = fn.output}, ctx_);
        scene.addItem(item);
        Endpoints endpoints;
        if (!addSignature(endpoints, *item)) {
          return nullptr;
        }
        return block(fn.body, std::move(endpoints), *item->body()) ? item : nullptr;
      }

      bool block(const pt::Block& block, Endpoints endpoints, QGraphicsItem& scope) {
        for (const pt::Node* node : stackOrder(block.nodes)) {
          if (!(this->node(*node, endpoints, scope))) {
            return false;
          }
        }
        std::vector<const pt::Conduit*> conduits;
        for (const auto& entry : block.conduits) {
          conduits.push_back(&entry.second);
        }
        std::ranges::sort(conduits, {}, &pt::Conduit::id);
        for (const pt::Conduit* conduit : conduits) {
          if (!this->conduit(*conduit, endpoints, scope)) {
            return false;
          }
        }
        return true;
      }

      FluirNode* conditional(const pt::Conditional& node, Endpoints& endpoints, QGraphicsItem& scope) {
        auto* item = new Conditional(node.id,
                                     node.location,
                                     {.condition = node.condition, .inputs = node.inputs, .outputs = node.outputs},
                                     ctx_,
                                     &scope);
        Endpoints inner;
        if (!addInnerPorts(inner, *item)) {
          return nullptr;
        }
        const bool wired = endpoints.add(node.id, outerTerminalsOf(*item)) &&
                           block(*node.thenScope, inner, *item->thenBranch()) &&
                           block(*node.elseScope, inner, *item->elseBranch());
        return wired ? item : nullptr;
      }

      bool conduit(const pt::Conduit& conduit, Endpoints& endpoints, QGraphicsItem& scope) {
        Terminal* source = endpoints.source(conduit.input, conduit.index);
        if (!source || conduit.children.empty() || !endpoints.add(conduit.id)) {
          return false;
        }
        std::vector<Terminal*> sinks;
        for (const pt::Conduit::Output& output : conduit.children) {
          sinks.push_back(endpoints.sink(output.target, output.index));
          if (!sinks.back()) {
            return false;
          }
        }
        new Conduit(conduit.id, source, std::move(sinks), ctx_, &scope);
        return true;
      }

      const EditorContext& ctx_;
    };

  }  // namespace

  bool buildScene(const pt::ParseTree& tree, ModuleScene& scene) {
    scene.clear();
    scene.setHeader(tree.header);
    Builder builder(scene.context());
    for (const pt::Declaration* decl : stackOrder(tree.declarations)) {
      if (!builder.declaration(*decl, scene)) {
        scene.clear();
        return false;
      }
    }
    return true;
  }

  FluirNode& buildNode(const pt::Node& node, Scope& scope) {
    Endpoints endpoints;
    FluirNode* item = Builder(ModuleScene::of(scope).context()).node(node, endpoints, scope);
    if (!item) {
      throw std::logic_error("node contents do not wire up");
    }
    return *item;
  }

  FluirNode& buildDeclaration(const pt::Declaration& decl, ModuleScene& scene) {
    FluirNode* item = Builder(scene.context()).declaration(decl, scene);
    if (!item) {
      throw std::logic_error("declaration contents do not wire up");
    }
    return *item;
  }

}  // namespace fluir::editor::diagram
