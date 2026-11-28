#include "editor/diagram/sync.hpp"

#include <unordered_map>
#include <variant>

#include "editor/diagram/binary.hpp"
#include "editor/diagram/build.hpp"
#include "editor/diagram/call.hpp"
#include "editor/diagram/comment.hpp"
#include "editor/diagram/conditional.hpp"
#include "editor/diagram/constant.hpp"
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

    void place(FluirNode& item, const FlowGraphLocation& location) {
      if (item.location() != location) {
        item.setLocation(location);
      }
    }

    /** Deletes the items whose ids are missing from entries. */
    template <typename Entries>
    void removeMissing(NodeMap& items, const Entries& entries) {
      std::erase_if(items, [&](const auto& found) {
        if (entries.contains(found.first)) {
          return false;
        }
        // The scene or parent item owns it through a raw pointer: delete is how to remove it early
        delete found.second;
        return true;
      });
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
                            const auto* conditional = dynamic_cast<Conditional*>(&item);
                            if (!conditional) {
                              return false;
                            }
                            place(item, n.location);
                            syncBlock(*n.thenScope, *conditional->thenBranch());
                            syncBlock(*n.elseScope, *conditional->elseBranch());
                            return true;
                          },
                        },
                        node);
    }

    void syncBlock(const pt::Block& block, Scope& scope) {
      auto items = getDirectChildren(scope.childItems(), &scope);
      removeMissing(items, block.nodes);
      for (const auto& [id, node] : block.nodes) {
        const auto found = items.find(id);
        if (found != items.end()) {
          if (updateNode(*found->second, node)) {
            continue;
          }
          // Another kind holds this id: delete it (its scene or parent owns it) before building anew.
          delete found->second;
        }
        buildNode(node, scope);
      }
    }

    /** Updates item to show decl if it is of the kind of decl.
     *
     * \return true if item was updated, false otherwise
     */
    bool updateDeclaration(FluirNode& item, const pt::Declaration& decl) {
      return std::visit(fluir::util::Overloaded{
                          [&](const pt::Comment& c) { return updateLeaf<Comment>(item, c); },
                          [&](const pt::FunctionDecl& fn) {
                            const auto* function = dynamic_cast<Function*>(&item);
                            if (!function) {
                              return false;
                            }
                            place(item, fn.location);
                            syncBlock(fn.body, *function->body());
                            return true;
                          },
                        },
                        decl);
    }

  }  // namespace

  void sync(const pt::ParseTree& tree, ModuleScene& scene) {
    auto items = getDirectChildren(scene.items(), nullptr);
    removeMissing(items, tree.declarations);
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
