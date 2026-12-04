#include "editor/commands/delete_conduit.hpp"

#include <iterator>
#include <utility>

#include "editor/core/scope_path.hpp"

namespace fluir::editor {
  namespace {

    pt::Block* blockOf(pt::ParseTree& tree, const fluir::FullID& path) {
      return path.empty() ? nullptr : blockAt(tree, {path.begin(), std::prev(path.end())});
    }

  }  // namespace

  DeleteConduit::DeleteConduit(fluir::FullID path) : path_(std::move(path)) { }

  void DeleteConduit::execute(pt::ParseTree& tree) {
    if (auto* block = blockOf(tree, path_)) {
      removed_ = block->conduits.extract(path_.back());
    }
  }

  void DeleteConduit::undo(pt::ParseTree& tree) {
    if (auto* block = blockOf(tree, path_)) {
      block->conduits.insert(std::move(removed_));
    }
  }

}  // namespace fluir::editor
