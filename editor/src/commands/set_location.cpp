#include "editor/commands/set_location.hpp"

#include <utility>
#include <variant>

#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  SetLocation::SetLocation(fluir::FullID elementID, FlowGraphLocation location) :
    elementID_(std::move(elementID)), location_(location) { }

  void SetLocation::execute(pt::ParseTree& tree) { swap(tree); }

  void SetLocation::undo(pt::ParseTree& tree) { swap(tree); }

  void SetLocation::swap(pt::ParseTree& tree) {
    if (const auto element = elementAt(tree, elementID_)) {
      std::visit([this](auto* found) { std::swap(found->location, location_); }, *element);
    }
  }

}  // namespace fluir::editor
