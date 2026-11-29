#include "editor/commands/move_port.hpp"

#include <utility>

#include "editor/commands/find_port.hpp"
#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  MovePort::MovePort(fluir::FullID conditionalId, fluir::ID innerId, int y) :
    conditionalId_(std::move(conditionalId)), innerId_(innerId), y_(y) { }

  void MovePort::execute(pt::ParseTree& tree) { swap(tree); }

  void MovePort::undo(pt::ParseTree& tree) { swap(tree); }

  void MovePort::swap(pt::ParseTree& tree) {
    if (auto* conditional = elementAt<pt::Conditional>(tree, conditionalId_)) {
      if (pt::BlockPort* port = findPort(*conditional, innerId_)) {
        std::swap(port->y, y_);
      }
    }
  }

}  // namespace fluir::editor
