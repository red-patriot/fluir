#include "editor/commands/add_parameter.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include <fmt/format.h>

#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  AddParameter::AddParameter(fluir::ID fnId, pt::FunctionParameter data) : fnId_(fnId), data_(std::move(data)) { }

  void AddParameter::execute(pt::ParseTree& tree) {
    auto* function = elementAt<pt::FunctionDecl>(tree, {fnId_});
    if (!function) {
      return;
    }
    if (!function->input) {
      function->input.emplace();
    }
    auto& params = function->input->parameters;
    if (std::ranges::contains(params, data_.id, &pt::FunctionParameter::id)) {
      throw std::logic_error(fmt::format("AddParameter: id {} is already in use", data_.id));
    }
    params.push_back(data_);
  }

  void AddParameter::undo(pt::ParseTree& tree) {
    auto* function = elementAt<pt::FunctionDecl>(tree, {fnId_});
    if (function && function->input) {
      std::erase_if(function->input->parameters, [this](const auto& param) { return param.id == data_.id; });
    }
  }

}  // namespace fluir::editor
