#include "editor/commands/set_param_type.hpp"

#include <algorithm>
#include <utility>

#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  SetParamType::SetParamType(fluir::ID fnId, fluir::ID paramId, std::string type) :
    fnId_(fnId), paramId_(paramId), type_(std::move(type)) { }

  void SetParamType::execute(pt::ParseTree& tree) { swap(tree); }

  void SetParamType::undo(pt::ParseTree& tree) { swap(tree); }

  void SetParamType::swap(pt::ParseTree& tree) {
    auto* function = elementAt<pt::FunctionDecl>(tree, {fnId_});
    if (!function || !function->input) {
      return;
    }
    auto& params = function->input->parameters;
    if (const auto param = std::ranges::find(params, paramId_, &pt::FunctionParameter::id); param != params.end()) {
      std::swap(param->typeName, type_);
    }
  }

}  // namespace fluir::editor
