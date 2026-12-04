#include "editor/commands/add_element.hpp"

#include <stdexcept>
#include <utility>

#include <fmt/format.h>

#include "editor/core/scope_path.hpp"

namespace fluir::editor {
  namespace {

    template <class Element>
    fluir::ID idOf(const Element& element) {
      return std::visit([](const auto& e) { return e.id; }, element);
    }

    template <class Elements, class Element>
    void insert(Elements& elements, const Element& element) {
      auto id = idOf(element);
      if (!elements.emplace(id, element).second) {
        throw std::logic_error(fmt::format("AddElement: id {} is already in use", id));
      }
    }

  }  // namespace

  AddElement::AddElement(fluir::FullID scope, pt::Node node) : scope_(std::move(scope)), element_(std::move(node)) { }

  AddElement::AddElement(pt::Declaration declaration) : element_(std::move(declaration)) { }

  void AddElement::execute(pt::ParseTree& tree) {
    if (const auto* declaration = std::get_if<pt::Declaration>(&element_)) {
      insert(tree.declarations, *declaration);
    } else if (auto* block = blockAt(tree, scope_)) {
      insert(block->nodes, std::get<pt::Node>(element_));
    }
  }

  void AddElement::undo(pt::ParseTree& tree) {
    if (const auto* declaration = std::get_if<pt::Declaration>(&element_)) {
      tree.declarations.erase(idOf(*declaration));
    } else if (auto* block = blockAt(tree, scope_)) {
      block->nodes.erase(idOf(std::get<pt::Node>(element_)));
    }
  }

}  // namespace fluir::editor
