#include "editor/diagram/sync.hpp"

#include <unordered_map>
#include <variant>

#include "editor/diagram/binary.hpp"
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

    /** Shows the given data on node if it is of type Item */
    template <typename Item, typename Data>
    void update(FluirNode& node, const Data& data) {
      auto* item = dynamic_cast<Item*>(&node);
      if (item && item->data() != data) {
        item->show(data);
      }
    }

    void place(FluirNode& item, const FlowGraphLocation& location) {
      if (item.location() != location) {
        item.setLocation(location);
      }
    }

    void syncBlock(const pt::Block& block, const Scope& scope) {
      const auto items = getDirectChildren(scope.childItems(), &scope);
      for (const auto& [id, node] : block.nodes) {
        const auto found = items.find(id);
        if (found == items.end()) {
          continue;
        }
        FluirNode& item = *found->second;
        std::visit(fluir::util::Overloaded{
                     [&](const pt::Constant& n) { update<Constant>(item, n); },
                     [&](const pt::Binary& n) { update<Binary>(item, n); },
                     [&](const pt::Unary& n) { update<Unary>(item, n); },
                     [&](const pt::Call& n) { update<Call>(item, n); },
                     [&](const pt::Comment& n) { update<Comment>(item, n); },
                     [&](const pt::Conditional& n) {
                       if (const auto* conditional = dynamic_cast<Conditional*>(&item)) {
                         place(item, n.location);
                         syncBlock(*n.thenScope, *conditional->thenBranch());
                         syncBlock(*n.elseScope, *conditional->elseBranch());
                       }
                     },
                   },
                   node);
      }
    }

  }  // namespace

  void sync(const pt::ParseTree& tree, ModuleScene& scene) {
    const auto items = getDirectChildren(scene.items(), nullptr);
    for (const auto& [id, decl] : tree.declarations) {
      const auto found = items.find(id);
      if (found == items.end()) {
        continue;
      }
      FluirNode& item = *found->second;
      std::visit(fluir::util::Overloaded{
                   [&](const pt::Comment& c) { update<Comment>(item, c); },
                   [&](const pt::FunctionDecl& fn) {
                     if (const auto* function = dynamic_cast<Function*>(&item)) {
                       place(item, fn.location);
                       syncBlock(fn.body, *function->body());
                     }
                   },
                 },
                 decl);
    }
  }

}  // namespace fluir::editor::diagram
