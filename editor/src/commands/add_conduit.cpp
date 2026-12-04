#include "editor/commands/add_conduit.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include <fmt/format.h>

#include "editor/commands/cut_conduits.hpp"
#include "editor/core/scope_path.hpp"

namespace fluir::editor {

  AddConduit::AddConduit(fluir::FullID scope, pt::Conduit conduit) :
    scope_(std::move(scope)), conduit_(std::move(conduit)) { }

  void AddConduit::execute(pt::ParseTree& tree) {
    auto* block = blockAt(tree, scope_);
    if (!block) {
      return;
    }
    if (block->conduits.contains(conduit_.id)) {
      throw std::logic_error(fmt::format("AddConduit: id {} is already in use", conduit_.id));
    }
    cutConduits_ = cutConduits(
      *block,
      [](const pt::Conduit&) { return false; },
      [this](const pt::Conduit::Output& output) { return std::ranges::contains(conduit_.children, output); });
    block->conduits.emplace(conduit_.id, conduit_);
  }

  void AddConduit::undo(pt::ParseTree& tree) {
    if (auto* block = blockAt(tree, scope_)) {
      block->conduits.erase(conduit_.id);
      restoreConduits(*block, cutConduits_);
    }
  }

}  // namespace fluir::editor
