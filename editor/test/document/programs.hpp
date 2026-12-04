#ifndef FLUIR_EDITOR_TEST_DOCUMENT_PROGRAMS_HPP
#define FLUIR_EDITOR_TEST_DOCUMENT_PROGRAMS_HPP

#include <string>
#include <utility>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/core/scope_path.hpp"

namespace fluir::editor::test {

  inline pt::Constant constantNode(ID id, std::string value) {
    return {.id = id, .location = {}, .value = std::move(value), .typeTag = pt::Constant::F64};
  }

  inline pt::Comment commentNode(ID id, std::string text = "") {
    return {.id = id, .location = {}, .text = std::move(text)};
  }

  inline pt::FunctionDecl functionNode(ID id, std::string name) {
    return {.id = id, .location = {}, .name = std::move(name), .body = {}, .input = {}, .output = {}};
  }

  /** Creates a basic testing program */
  inline pt::ParseTree basicProgram() {
    pt::ParseTree tree;

    tree.declarations.emplace(1, functionNode(1, "foo"));

    {
      pt::FunctionDecl bar = functionNode(2, "bar");
      bar.body.nodes.emplace(1, pt::Binary{.id = 1, .location = {}, .op = fluir::Operator::PLUS});
      bar.body.nodes.emplace(2, constantNode(2, "3.0"));
      bar.body.nodes.emplace(3, constantNode(3, "2.0"));
      bar.body.nodes.emplace(20, commentNode(20, "note"));
      tree.declarations.emplace(2, std::move(bar));
    }

    {
      pt::FunctionDecl qux = functionNode(3, "qux");
      qux.body.nodes.emplace(2, pt::Unary{.id = 2, .location = {}, .op = fluir::Operator::MINUS});
      qux.body.nodes.emplace(3, constantNode(3, "1.0"));
      tree.declarations.emplace(3, std::move(qux));
    }

    {
      pt::FunctionDecl branchy = functionNode(5, "branchy");
      pt::Conditional cond{.id = 1,
                           .location = {},
                           .condition = {.innerId = 1, .y = 10},
                           .inputs = {},
                           .outputs = {},
                           .thenScope = xyz::indirect<pt::Block>{},
                           .elseScope = xyz::indirect<pt::Block>{}};
      cond.thenScope->nodes.emplace(2, constantNode(2, "7.0"));
      cond.elseScope->nodes.emplace(3, commentNode(3, "else"));
      branchy.body.nodes.emplace(1, std::move(cond));
      tree.declarations.emplace(5, std::move(branchy));
    }

    tree.declarations.emplace(10, commentNode(10, "top"));
    return tree;
  }

  /** `basicProgram` with bar's constants wired to its operators. */
  inline pt::ParseTree wiredProgram() {
    pt::ParseTree tree = basicProgram();
    pt::Block& body = *blockAt(tree, {2});
    body.nodes.emplace(4, pt::Unary{.id = 4, .location = {}, .op = fluir::Operator::MINUS});
    body.conduits.emplace(30, pt::Conduit{.id = 30, .input = 2, .index = 0, .children = {{.target = 1, .index = 0}}});
    body.conduits.emplace(
      31,
      pt::Conduit{
        .id = 31, .input = 3, .index = 0, .children = {{.target = 1, .index = 1}, {.target = 4, .index = 0}}});
    return tree;
  }

}  // namespace fluir::editor::test

#endif
