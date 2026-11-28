#include <stdexcept>
#include <utility>
#include <variant>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "document/programs.hpp"
#include "editor/commands/add_element.hpp"
#include "editor/commands/delete_element.hpp"
#include "editor/core/scope_path.hpp"

namespace pt = fluir::pt;
using fluir::editor::AddElement;
using fluir::editor::blockAt;
using fluir::editor::DeleteElement;
using fluir::editor::ELSE_BRANCH_ID;
using fluir::editor::THEN_BRANCH_ID;
using fluir::editor::test::commentNode;
using fluir::editor::test::constantNode;
using fluir::editor::test::functionNode;

namespace {

  pt::ParseTree wiredProgram() {
    pt::ParseTree tree = fluir::editor::test::basicProgram();
    pt::Block& body = *blockAt(tree, {2});
    // Wire up bar as an example
    body.nodes.emplace(4, pt::Unary{.id = 4, .location = {}, .op = fluir::Operator::MINUS});
    body.conduits.emplace(30, pt::Conduit{.id = 30, .input = 2, .index = 0, .children = {{.target = 1, .index = 0}}});
    body.conduits.emplace(
      31,
      pt::Conduit{
        .id = 31, .input = 3, .index = 0, .children = {{.target = 1, .index = 1}, {.target = 4, .index = 0}}});
    return tree;
  }

}  // namespace

class TestAddElement : public ::testing::Test {
 public:
  const pt::ParseTree original = fluir::editor::test::basicProgram();
  pt::ParseTree expected = original;
  pt::ParseTree tree = original;
};

TEST_F(TestAddElement, AddsNodeToAFunctionBody) {
  blockAt(expected, {2})->nodes.emplace(90, constantNode(90, "4.0"));
  AddElement uut({2}, constantNode(90, "4.0"));

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);
}

TEST_F(TestAddElement, AddsNodeInsideABranch) {
  blockAt(expected, {5, 1, THEN_BRANCH_ID})->nodes.emplace(90, constantNode(90, "4.0"));
  AddElement uut({5, 1, THEN_BRANCH_ID}, constantNode(90, "4.0"));

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestAddElement, AddsTopLevelDeclaration) {
  expected.declarations.emplace(90, commentNode(90, "new"));
  AddElement comment(commentNode(90, "new"));

  comment.execute(tree);
  EXPECT_EQ(tree, expected);

  expected.declarations.emplace(91, functionNode(91, "baz"));
  AddElement function(functionNode(91, "baz"));

  function.execute(tree);
  EXPECT_EQ(tree, expected);

  function.undo(tree);
  comment.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestAddElement, AddsConditionalWithChildren) {
  pt::Conditional cond{.id = 90,
                       .location = {},
                       .condition = {.innerId = 1, .y = 10},
                       .inputs = {},
                       .outputs = {},
                       .thenScope = xyz::indirect<pt::Block>{},
                       .elseScope = xyz::indirect<pt::Block>{}};
  cond.thenScope->nodes.emplace(2, constantNode(2, "4.0"));
  blockAt(expected, {2})->nodes.emplace(90, cond);
  AddElement uut({2}, cond);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestAddElement, ThrowsOnIdAlreadyInScope) {
  AddElement uut({2}, constantNode(2, "4.0"));

  EXPECT_THROW(uut.execute(tree), std::logic_error);
  EXPECT_EQ(tree, original);
}

TEST_F(TestAddElement, IgnoresMissingScope) {
  AddElement uut({99}, constantNode(90, "4.0"));

  uut.execute(tree);
  EXPECT_EQ(tree, original);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

class TestDeleteElement : public ::testing::Test {
 public:
  const pt::ParseTree original = fluir::editor::test::basicProgram();
  pt::ParseTree expected = original;
  pt::ParseTree tree = original;
  const pt::ParseTree wired = wiredProgram();
};

TEST_F(TestDeleteElement, DeletesUnwiredNode) {
  blockAt(expected, {2})->nodes.erase(20);
  DeleteElement uut({2, 20});

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);
}

TEST_F(TestDeleteElement, DeletesNodeInsideBranch) {
  blockAt(expected, {5, 1, THEN_BRANCH_ID})->nodes.erase(2);
  DeleteElement uut({5, 1, THEN_BRANCH_ID, 2});

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestDeleteElement, DeletesTopLevelDeclaration) {
  expected.declarations.erase(10);
  DeleteElement comment({10});

  comment.execute(tree);
  EXPECT_EQ(tree, expected);

  expected.declarations.erase(5);
  DeleteElement function({5});

  function.execute(tree);
  EXPECT_EQ(tree, expected);

  function.undo(tree);
  comment.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestDeleteElement, DeletesContainerWithChildren) {
  blockAt(expected, {5})->nodes.erase(1);
  DeleteElement uut({5, 1});

  uut.execute(tree);
  EXPECT_EQ(tree, expected);
  EXPECT_EQ(blockAt(tree, {5, 1, THEN_BRANCH_ID}), nullptr);
  EXPECT_EQ(blockAt(tree, {5, 1, ELSE_BRANCH_ID}), nullptr);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestDeleteElement, DropsConduitsFromDeletedSource) {
  tree = wired;
  expected = wired;
  blockAt(expected, {2})->nodes.erase(3);
  blockAt(expected, {2})->conduits.erase(31);
  DeleteElement uut({2, 3});

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, wired);
}

TEST_F(TestDeleteElement, CutsSinksToDeletedTarget) {
  tree = wired;
  expected = wired;
  blockAt(expected, {2})->nodes.erase(1);
  blockAt(expected, {2})->conduits.erase(30);
  blockAt(expected, {2})->conduits.at(31).children = {{.target = 4, .index = 0}};
  DeleteElement uut({2, 1});

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, wired);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);
}

TEST_F(TestDeleteElement, IgnoresMissingScopeId) {
  for (const fluir::FullID& path : {fluir::FullID{2, 99}, fluir::FullID{99}}) {
    DeleteElement uut(path);

    uut.execute(tree);
    EXPECT_EQ(tree, original);

    uut.undo(tree);
    EXPECT_EQ(tree, original);
  }
}
