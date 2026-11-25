#include "editor/document/tree_path.hpp"

#include <iterator>
#include <variant>

#include "editor/core/scope_path.hpp"

namespace fluir::editor {
  namespace {
    template <class ElementT, class TreeT>
    std::optional<ElementT> doElementAt(TreeT& tree, const fluir::FullID& path) {
      if (path.empty() || path.back() == fluir::INVALID_ID) {
        return std::nullopt;
      }
      if (path.size() == 1) {
        const auto decl = tree.declarations.find(path.front());
        if (decl == tree.declarations.end()) {
          return std::nullopt;
        }
        return std::visit([](auto& decl) { return ElementT{&decl}; }, decl->second);
      }
      // Find the block containing the node
      auto* block = blockAt(tree, fluir::FullID(path.begin(), std::prev(path.end())));
      if (!block) {
        return std::nullopt;
      }
      const auto node = block->nodes.find(path.back());
      if (node == block->nodes.end()) {
        return std::nullopt;
      }
      return std::visit([](auto& n) { return ElementT{&n}; }, node->second);
    }
  }  // namespace

  std::optional<Element> elementAt(pt::ParseTree& tree, const fluir::FullID& path) {
    return doElementAt<Element>(tree, path);
  }

  std::optional<ConstElement> elementAt(const pt::ParseTree& tree, const fluir::FullID& path) {
    return doElementAt<ConstElement>(tree, path);
  }
}  // namespace fluir::editor
