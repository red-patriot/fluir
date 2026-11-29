#include "editor/commands/set_param_name.hpp"

#include <algorithm>
#include <utility>

#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  SetParamName::SetParamName(fluir::ID fnId, fluir::ID paramId, std::string name) :
    fnId_(fnId), paramId_(paramId), name_(std::move(name)) { }

  void SetParamName::execute(pt::ParseTree& tree) { swap(tree); }

  void SetParamName::undo(pt::ParseTree& tree) { swap(tree); }

  void SetParamName::swap(pt::ParseTree& tree) {
    auto* function = elementAt<pt::FunctionDecl>(tree, {fnId_});
    if (!function || !function->input) {
      return;
    }
    auto& params = function->input->parameters;
    if (const auto param = std::ranges::find(params, paramId_, &pt::FunctionParameter::id); param != params.end()) {
      std::swap(param->name, name_);
    }
  }

}  // namespace fluir::editor
