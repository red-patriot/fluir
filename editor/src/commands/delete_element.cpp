#include "editor/commands/delete_element.hpp"

#include <iterator>
#include <utility>

#include "editor/commands/cut_conduits.hpp"
#include "editor/core/scope_path.hpp"

namespace fluir::editor {
  namespace {

    fluir::FullID scopeOf(const fluir::FullID& path) { return {path.begin(), std::prev(path.end())}; }

  }  // namespace

  DeleteElement::DeleteElement(fluir::FullID id) : id_(std::move(id)) { }

  void DeleteElement::execute(pt::ParseTree& tree) {
    cutConduits_.clear();
    if (id_.empty()) {
      return;
    }
    if (id_.size() == 1) {
      removed_ = tree.declarations.extract(id_.back());
      return;
    }
    if (auto* block = blockAt(tree, scopeOf(id_))) {
      auto node = block->nodes.extract(id_.back());
      if (node) {
        const fluir::ID deleted = id_.back();
        cutConduits_ = cutConduits(
          *block,
          [deleted](const pt::Conduit& conduit) { return conduit.input == deleted; },
          [deleted](const pt::Conduit::Output& output) { return output.target == deleted; });
      }
      removed_ = std::move(node);
    }
  }

  void DeleteElement::undo(pt::ParseTree& tree) {
    if (auto* declaration = std::get_if<DeclarationHandle>(&removed_)) {
      tree.declarations.insert(std::move(*declaration));
      return;
    }
    auto& node = std::get<NodeHandle>(removed_);
    if (!node) {
      return;
    }
    if (auto* block = blockAt(tree, scopeOf(id_))) {
      block->nodes.insert(std::move(node));
      restoreConduits(*block, cutConduits_);
    }
  }

}  // namespace fluir::editor
