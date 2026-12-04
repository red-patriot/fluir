#include "editor/core/scope_path.hpp"

#include <cstddef>
#include <type_traits>
#include <variant>

namespace fluir::editor {
  namespace {
    template <class TreeT>
    using BlockT = std::conditional_t<std::is_const_v<TreeT>, const pt::Block, pt::Block>;

    template <class TreeT>
    BlockT<TreeT>* findBlock(TreeT& tree, const fluir::FullID& id) {
      // TODO: Make this more generic to handle other control-flow structures
      if (id.empty() || id.size() % 2 == 0) {
        return nullptr;
      }
      const auto decl = tree.declarations.find(id.front());
      auto* fn = decl == tree.declarations.end() ? nullptr : std::get_if<pt::FunctionDecl>(&decl->second);
      BlockT<TreeT>* block = fn == nullptr ? nullptr : &fn->body;
      for (std::size_t i = 1; block != nullptr && i < id.size(); ++i) {
        const auto node = block->nodes.find(id[i]);
        if (node == block->nodes.end()) {
          return nullptr;
        }
        if (auto* conditional = std::get_if<pt::Conditional>(&node->second); conditional) {
          ++i;  // Step into the branches of the conditional
          switch (id[i]) {
            case THEN_BRANCH_ID:
              block = &*conditional->thenScope;
              break;
            case ELSE_BRANCH_ID:
              block = &*conditional->elseScope;
              break;
            default:
              return nullptr;
          }
        } else {
          return nullptr;
        }
        // TODO: handle other node types as they are defined here
      }
      return block;
    }
  }  // namespace

  const pt::Block* blockAt(const pt::ParseTree& tree, const fluir::FullID& id) { return findBlock(tree, id); }

  pt::Block* blockAt(pt::ParseTree& tree, const fluir::FullID& id) { return findBlock(tree, id); }
}  // namespace fluir::editor
