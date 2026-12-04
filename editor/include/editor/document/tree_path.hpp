#ifndef FLUIR_EDITOR_DOCUMENT_TREE_PATH_HPP
#define FLUIR_EDITOR_DOCUMENT_TREE_PATH_HPP

#include <optional>
#include <variant>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"

namespace fluir::editor {
  using Element =
    std::variant<pt::FunctionDecl*, pt::Comment*, pt::Constant*, pt::Binary*, pt::Unary*, pt::Call*, pt::Conditional*>;
  using ConstElement = std::variant<pt::FunctionDecl const*,
                                    pt::Comment const*,
                                    pt::Constant const*,
                                    pt::Binary const*,
                                    pt::Unary const*,
                                    pt::Call const*,
                                    pt::Conditional const*>;

  /** Element at `path` the given ID, or empty if there is none */
  std::optional<Element> elementAt(pt::ParseTree& tree, const fluir::FullID& id);
  /** Element at `path` the given ID, or empty if there is none */
  std::optional<ConstElement> elementAt(const pt::ParseTree& tree, const fluir::FullID& id);

  /** Element at the given id if it is of type `T`, null if not found or the wrong type */
  template <class T>
  T* elementAt(pt::ParseTree& tree, const fluir::FullID& id) {
    const auto element = elementAt(tree, id);
    if (!element) {
      return nullptr;
    }
    auto* found = std::get_if<T*>(&*element);
    return found ? *found : nullptr;
  }

  /** Element at the given id if it is of type `T`, null if not found or the wrong type */
  template <class T>
  const T* elementAt(const pt::ParseTree& tree, const fluir::FullID& id) {
    const auto element = elementAt(tree, id);
    if (!element) {
      return nullptr;
    }
    const auto* found = std::get_if<const T*>(&*element);
    return found ? *found : nullptr;
  }
}  // namespace fluir::editor

#endif
