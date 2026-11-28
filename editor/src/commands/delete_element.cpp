#include "editor/commands/delete_element.hpp"

#include <algorithm>
#include <iterator>
#include <utility>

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
        cutConduits(*block);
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
      for (const pt::Conduit& conduit : cutConduits_) {
        block->conduits.insert_or_assign(conduit.id, conduit);
      }
    }
  }

  void DeleteElement::cutConduits(pt::Block& block) {
    const fluir::ID deleted = id_.back();
    const auto toDeleted = [deleted](const pt::Conduit::Output& output) { return output.target == deleted; };

    for (auto it = block.conduits.begin(); it != block.conduits.end();) {
      pt::Conduit& conduit = it->second;
      const bool fromDeleted = conduit.input == deleted;
      if (!fromDeleted && std::ranges::none_of(conduit.children, toDeleted)) {
        ++it;
        continue;
      }
      cutConduits_.push_back(conduit);
      std::erase_if(conduit.children, toDeleted);
      it = fromDeleted || conduit.children.empty() ? block.conduits.erase(it) : std::next(it);
    }
  }

}  // namespace fluir::editor
