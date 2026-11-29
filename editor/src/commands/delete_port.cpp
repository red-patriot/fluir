#include "editor/commands/delete_port.hpp"

#include <algorithm>
#include <iterator>
#include <utility>

#include "editor/commands/cut_conduits.hpp"
#include "editor/core/scope_path.hpp"
#include "editor/document/tree_path.hpp"

namespace fluir::editor {
  namespace {

    /** Returns the block holding the conditional at the given id. */
    pt::Block* parentBlockOf(pt::ParseTree& tree, const fluir::FullID& conditionalId) {
      return blockAt(tree, fluir::FullID(conditionalId.begin(), std::prev(conditionalId.end())));
    }

    /** Drops the branch's conduits connected to the given ID. */
    std::vector<pt::Conduit> cutInside(pt::Block& branch, fluir::ID innerId) {
      // @CLAUDE: Should this function be a general helper in cut_conduits.hpp instead? let's discuss
      return cutConduits(
        branch,
        [innerId](const pt::Conduit& conduit) { return conduit.input == innerId; },
        [innerId](const pt::Conduit::Output& output) { return output.target == innerId; });
    }

    /** Drops the wires on the conditional's terminal at `index`.
     * \return the originals of the conduits edited.
     */
    std::vector<pt::Conduit> cutOutside(pt::Block& block, fluir::ID conditionalId, bool output, int index) {
      const auto isFrom = [&](const pt::Conduit& conduit) { return output && conduit.input == conditionalId; };
      const auto isTo = [&](const pt::Conduit::Output& sink) { return !output && sink.target == conditionalId; };

      std::vector<pt::Conduit> originals;
      for (const auto& [id, conduit] : block.conduits) {
        if ((isFrom(conduit) && conduit.index >= index) || std::ranges::any_of(conduit.children, [&](const auto& sink) {
              return isTo(sink) && sink.index >= index;
            })) {
          originals.push_back(conduit);
        }
      }
      cutConduits(
        block,
        [&](const pt::Conduit& conduit) { return isFrom(conduit) && conduit.index == index; },
        [&](const pt::Conduit::Output& sink) { return isTo(sink) && sink.index == index; });
      for (auto& [id, conduit] : block.conduits) {
        if (isFrom(conduit) && conduit.index > index) {
          --conduit.index;
        }
        for (pt::Conduit::Output& sink : conduit.children) {
          if (isTo(sink) && sink.index > index) {
            --sink.index;
          }
        }
      }
      return originals;
    }

  }  // namespace

  DeletePort::DeletePort(fluir::FullID conditionalId, fluir::ID innerId) :
    conditionalId_(std::move(conditionalId)), innerId_(innerId) { }

  void DeletePort::execute(pt::ParseTree& tree) {
    removed_.reset();
    auto* conditional = elementAt<pt::Conditional>(tree, conditionalId_);
    if (!conditional) {
      return;
    }
    for (const bool output : {false, true}) {
      pt::BlockPorts& ports = output ? conditional->outputs : conditional->inputs;
      const auto port = std::ranges::find(ports, innerId_, &pt::BlockPort::innerId);
      if (port == ports.end()) {
        continue;
      }
      removed_ = Removed{.output = output, .position = std::distance(ports.begin(), port), .data = *port};
      ports.erase(port);
      thenConduits_ = cutInside(*conditional->thenScope, innerId_);
      elseConduits_ = cutInside(*conditional->elseScope, innerId_);
      // Input terminal 0 is the condition's.
      const int index = static_cast<int>(removed_->position) + (output ? 0 : 1);
      outerConduits_ = cutOutside(*parentBlockOf(tree, conditionalId_), conditional->id, output, index);
      return;
    }
  }

  void DeletePort::undo(pt::ParseTree& tree) {
    auto* conditional = elementAt<pt::Conditional>(tree, conditionalId_);
    if (!removed_ || !conditional) {
      return;
    }
    pt::BlockPorts& ports = removed_->output ? conditional->outputs : conditional->inputs;
    ports.insert(std::next(ports.begin(), removed_->position), removed_->data);
    restoreConduits(*conditional->thenScope, thenConduits_);
    restoreConduits(*conditional->elseScope, elseConduits_);
    restoreConduits(*parentBlockOf(tree, conditionalId_), outerConduits_);
  }

}  // namespace fluir::editor
