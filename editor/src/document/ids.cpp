#include "editor/document/ids.hpp"

#include <algorithm>
#include <variant>

#include "editor/core/scope_path.hpp"
#include "editor/document/tree_path.hpp"

namespace fluir::editor {
  // TODO: This could be simplified by using some caching later, simplify that later
  namespace {

    fluir::ID largestIn(const pt::Block& block) {
      fluir::ID largest = fluir::INVALID_ID;
      for (const auto& [id, node] : block.nodes) {
        largest = std::max(largest, id);
      }
      for (const auto& [id, conduit] : block.conduits) {
        largest = std::max(largest, id);
      }
      return largest;
    }

    fluir::ID largestIn(const pt::FunctionDecl& fn) {
      fluir::ID largest = largestIn(fn.body);
      if (fn.input) {
        for (const pt::FunctionParameter& param : fn.input->parameters) {
          largest = std::max(largest, param.id);
        }
      }
      if (fn.output && fn.output->ret) {
        largest = std::max(largest, fn.output->ret->id);
      }
      return largest;
    }

    fluir::ID largestIn(const pt::Conditional& cond) {
      fluir::ID largest = std::max(largestIn(*cond.thenScope), largestIn(*cond.elseScope));
      largest = std::max(largest, cond.condition.innerId);
      for (const pt::BlockPort& port : cond.inputs) {
        largest = std::max(largest, port.innerId);
      }
      for (const pt::BlockPort& port : cond.outputs) {
        largest = std::max(largest, port.innerId);
      }
      return largest;
    }

  }  // namespace

  fluir::ID nextId(const pt::ParseTree& tree, const fluir::FullID& scope) {
    if (scope.empty()) {
      fluir::ID largest = fluir::INVALID_ID;
      for (const auto& [id, decl] : tree.declarations) {
        largest = std::max(largest, id);
      }
      return largest + 1;
    }
    if (scope.size() == 1) {
      const auto* fn = elementAt<pt::FunctionDecl>(tree, scope);
      return fn ? largestIn(*fn) + 1 : fluir::INVALID_ID;
    }
    // A branch shares its id space with its sibling branch and its conditional's ports.
    const bool isBranch = scope.back() == THEN_BRANCH_ID || scope.back() == ELSE_BRANCH_ID;
    const auto* cond = isBranch ? elementAt<pt::Conditional>(tree, {scope.begin(), scope.end() - 1}) : nullptr;
    return cond ? largestIn(*cond) + 1 : fluir::INVALID_ID;
  }

}  // namespace fluir::editor
