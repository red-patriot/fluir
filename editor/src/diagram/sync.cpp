#include "editor/diagram/sync.hpp"

#include <algorithm>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include "editor/diagram/binary.hpp"
#include "editor/diagram/build.hpp"
#include "editor/diagram/call.hpp"
#include "editor/diagram/comment.hpp"
#include "editor/diagram/conditional.hpp"
#include "editor/diagram/conduit.hpp"
#include "editor/diagram/constant.hpp"
#include "editor/diagram/endpoints.hpp"
#include "editor/diagram/function.hpp"
#include "editor/diagram/unary.hpp"
#include "fluir/util/overloaded.hpp"

namespace fluir::editor::diagram {
  namespace {

    using NodeMap = std::unordered_map<fluir::ID, FluirNode*>;

    /** Returns the nodes from items that are direct children of the parent.
     *
     * \param items all the items to check
     * \param parent the parent to search in (if null, searches the top-level)
     */
    NodeMap getDirectChildren(const QList<QGraphicsItem*>& items, const QGraphicsItem* parent) {
      NodeMap out;
      for (QGraphicsItem* item : items) {
        auto* node = dynamic_cast<FluirNode*>(item);
        if (node && node->parentItem() == parent) {
          out.emplace(node->id(), node);
        }
      }
      return out;
    }

    /** Removes the items whose ids are missing from entries. */
    template <typename Items, typename Entries, typename Remove>
    void removeMissing(Items& items, const Entries& entries, const Remove& remove) {
      std::erase_if(items, [&](const auto& found) {
        if (entries.contains(found.first)) {
          return false;
        }
        remove(found.second);
        return true;
      });
    }

    std::vector<Conduit*> conduitsIn(const Scope& scope) {
      std::vector<Conduit*> out;
      for (QGraphicsItem* child : scope.childItems()) {
        if (auto* conduit = dynamic_cast<Conduit*>(child)) {
          out.push_back(conduit);
        }
      }
      return out;
    }

    /** Deletes `node`, first dropping the conduits that end on it so none is left dangling. */
    void deleteNode(FluirNode* node, const Scope& scope) {
      const auto onNode = [node](const Terminal* end) { return end->endpoint() == node; };
      for (Conduit* conduit : conduitsIn(scope)) {
        if (onNode(conduit->source()) || std::ranges::any_of(conduit->sinks(), onNode)) {
          deleteConduit(conduit);
        }
      }
      // The parent item owns it through a raw pointer: delete is how to remove it early
      delete node;
    }

    /** Makes `scope`'s conduit items match `conduits`; its node items must already be in place. */
    void syncConduits(const pt::Block::Conduits& conduits, Scope& scope) {
      std::unordered_map<fluir::ID, Conduit*> items;
      for (Conduit* conduit : conduitsIn(scope)) {
        items.emplace(conduit->id(), conduit);
      }
      removeMissing(items, conduits, deleteConduit);
      const Endpoints endpoints = endpointsOf(scope);
      for (const auto& [id, conduit] : conduits) {
        Terminal* source = endpoints.source(conduit.input, conduit.index);
        std::vector<Terminal*> sinks;
        for (const pt::Conduit::Output& output : conduit.children) {
          sinks.push_back(endpoints.sink(output.target, output.index));
        }
        if (source == nullptr || sinks.empty() || std::ranges::contains(sinks, nullptr)) {
          throw std::logic_error("conduit does not wire up");
        }
        const auto found = items.find(id);
        if (found == items.end()) {
          new Conduit(id, source, std::move(sinks), ModuleScene::of(scope).context(), &scope);
        } else if (found->second->source() != source || found->second->sinks() != sinks) {
          found->second->setEnds(source, std::move(sinks));
        }
      }
    }

    void syncBlock(const pt::Block& block, Scope& scope);

    /** Shows data on item if it is of type Item.
     *
     * \return true if item is of type Item, false otherwise
     */
    template <typename Item, typename Data>
    bool updateLeaf(FluirNode& item, const Data& data) {
      auto* leaf = dynamic_cast<Item*>(&item);
      if (!leaf) {
        return false;
      }
      if (leaf->data() != data) {
        leaf->show(data);
      }
      return true;
    }

    /** Updates item to show node if it is of the kind of node.
     *
     * \return true if item was updated, false otherwise
     */
    bool updateNode(FluirNode& item, const pt::Node& node) {
      return std::visit(fluir::util::Overloaded{
                          [&](const pt::Constant& n) { return updateLeaf<Constant>(item, n); },
                          [&](const pt::Binary& n) { return updateLeaf<Binary>(item, n); },
                          [&](const pt::Unary& n) { return updateLeaf<Unary>(item, n); },
                          [&](const pt::Call& n) { return updateLeaf<Call>(item, n); },
                          [&](const pt::Comment& n) { return updateLeaf<Comment>(item, n); },
                          [&](const pt::Conditional& n) {
                            auto* conditional = dynamic_cast<Conditional*>(&item);
                            if (!conditional) {
                              return false;
                            }
                            const draw::Ports ports{.condition = n.condition, .inputs = n.inputs, .outputs = n.outputs};
                            if (conditional->location() != n.location || conditional->ports() != ports) {
                              conditional->show(ports, n.location);
                            }
                            syncBlock(*n.thenScope, *conditional->thenBranch());
                            syncBlock(*n.elseScope, *conditional->elseBranch());
                            return true;
                          },
                        },
                        node);
    }

    void syncBlock(const pt::Block& block, Scope& scope) {
      auto items = getDirectChildren(scope.childItems(), &scope);
      removeMissing(items, block.nodes, [&](FluirNode* node) { deleteNode(node, scope); });
      for (const auto& [id, node] : block.nodes) {
        const auto found = items.find(id);
        if (found != items.end()) {
          if (updateNode(*found->second, node)) {
            continue;
          }
          // If already held elsewhere, delete the other one before adding.
          deleteNode(found->second, scope);
        }
        buildNode(node, scope);
      }
      syncConduits(block.conduits, scope);
    }

    /** Updates item to show decl if it is of the kind of decl.
     *
     * \return true if item was updated, false otherwise
     */
    bool updateDeclaration(FluirNode& item, const pt::Declaration& decl) {
      return std::visit(fluir::util::Overloaded{
                          [&](const pt::Comment& c) { return updateLeaf<Comment>(item, c); },
                          [&](const pt::FunctionDecl& fn) {
                            auto* function = dynamic_cast<Function*>(&item);
                            if (!function) {
                              return false;
                            }
                            const draw::Signature signature{.name = fn.name, .input = fn.input, .output = fn.output};
                            if (function->location() != fn.location || function->signature() != signature) {
                              function->show(signature, fn.location);
                            }
                            syncBlock(fn.body, *function->body());
                            return true;
                          },
                        },
                        decl);
    }

  }  // namespace

  void sync(const pt::ParseTree& tree, ModuleScene& scene) {
    auto items = getDirectChildren(scene.items(), nullptr);
    // The scene owns each through a raw pointer: delete is how to remove it early
    removeMissing(items, tree.declarations, [](FluirNode* item) { delete item; });
    for (const auto& [id, decl] : tree.declarations) {
      const auto found = items.find(id);
      if (found != items.end()) {
        if (updateDeclaration(*found->second, decl)) {
          continue;
        }
        // Another kind holds this id: delete it (its scene or parent owns it) before building anew.
        delete found->second;
      }
      buildDeclaration(decl, scene);
    }
  }

}  // namespace fluir::editor::diagram
