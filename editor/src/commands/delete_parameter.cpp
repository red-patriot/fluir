#include "editor/commands/delete_parameter.hpp"

#include <algorithm>
#include <iterator>

#include "editor/commands/cut_conduits.hpp"
#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  DeleteParameter::DeleteParameter(fluir::ID fnId, fluir::ID paramId) : fnId_(fnId), paramId_(paramId) { }

  void DeleteParameter::execute(pt::ParseTree& tree) {
    removed_.reset();
    cutConduits_.clear();
    auto* function = elementAt<pt::FunctionDecl>(tree, {fnId_});
    if (!function || !function->input) {
      return;
    }
    auto& params = function->input->parameters;
    const auto param = std::ranges::find(params, paramId_, &pt::FunctionParameter::id);
    if (param == params.end()) {
      return;
    }
    position_ = std::distance(params.begin(), param);
    removed_ = *param;
    params.erase(param);
    cutConduits_ = cutConduits(
      function->body,
      [this](const pt::Conduit& conduit) { return conduit.input == paramId_; },
      [](const pt::Conduit::Output&) { return false; });
  }

  void DeleteParameter::undo(pt::ParseTree& tree) {
    auto* function = elementAt<pt::FunctionDecl>(tree, {fnId_});
    if (!removed_ || !function || !function->input) {
      return;
    }
    auto& params = function->input->parameters;
    params.insert(std::next(params.begin(), position_), *removed_);
    restoreConduits(function->body, cutConduits_);
  }

}  // namespace fluir::editor
