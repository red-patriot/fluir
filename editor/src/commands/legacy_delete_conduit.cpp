#include "editor/commands/legacy_delete_conduit.hpp"

namespace fluir::editor {

  LegacyDeleteConduit::LegacyDeleteConduit(diagram::Conduit& conduit) : conduit_(conduit), removed_(conduit) { }

  void LegacyDeleteConduit::redo() {
    conduit_.detach();
    removed_.remove();
  }

  void LegacyDeleteConduit::undo() {
    removed_.restore();
    conduit_.attach();
  }

}  // namespace fluir::editor
