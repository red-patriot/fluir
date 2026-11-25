#include "editor/document/tree_path.hpp"

#include <variant>

#include <gtest/gtest.h>

#include "document/programs.hpp"
#include "editor/core/scope_path.hpp"

namespace pt = fluir::pt;
using fluir::INVALID_ID;
using fluir::editor::elementAt;
using fluir::editor::ELSE_BRANCH_ID;
using fluir::editor::THEN_BRANCH_ID;
using fluir::editor::test::basicProgram;

namespace {
  const pt::FunctionDecl& fn(const pt::ParseTree& tree, fluir::ID id) {
    return std::get<pt::FunctionDecl>(tree.declarations.at(id));
  }
}  // namespace

class TestTreePath : public ::testing::Test {
 public:
  const pt::ParseTree tree = basicProgram();
};

TEST_F(TestTreePath, CanFindFunctionDecl) {
  const auto* found = elementAt<pt::FunctionDecl>(tree, {1});

  ASSERT_NE(found, nullptr);
  EXPECT_EQ(found->name, "foo");
}

TEST_F(TestTreePath, CanFindElementInFunction) {
  const auto* found = elementAt<pt::Binary>(tree, {2, 1});

  ASSERT_NE(found, nullptr);
  EXPECT_EQ(found->op, fluir::Operator::PLUS);
}

TEST_F(TestTreePath, CanFindTopLevelComment) {
  const auto* found = elementAt<pt::Comment>(tree, {10});

  ASSERT_NE(found, nullptr);
  EXPECT_EQ(found->id, 10);
}

TEST_F(TestTreePath, CanFindBodyComment) {
  const auto* found = elementAt<pt::Comment>(tree, {2, 20});

  ASSERT_NE(found, nullptr);
  EXPECT_EQ(found->id, 20);
}

TEST_F(TestTreePath, CanFindConditional) { EXPECT_NE(elementAt<pt::Conditional>(tree, {5, 1}), nullptr); }

TEST_F(TestTreePath, CanFindNodeInConditionalBranches) {
  const auto* then = elementAt<pt::Constant>(tree, {5, 1, THEN_BRANCH_ID, 2});

  ASSERT_NE(then, nullptr);
  EXPECT_EQ(then->id, 2);

  const auto* else_ = elementAt<pt::Comment>(tree, {5, 1, ELSE_BRANCH_ID, 3});

  ASSERT_NE(else_, nullptr);
  EXPECT_EQ(else_->id, 3);
}

TEST_F(TestTreePath, GenericLookupPointsIntoTheTree) {
  pt::ParseTree tree = basicProgram();

  const auto element = elementAt(tree, {2, 2});

  ASSERT_TRUE(element.has_value());
  const auto* const* constant = std::get_if<pt::Constant*>(&*element);
  ASSERT_NE(constant, nullptr);
  const pt::ParseTree& view = tree;
  EXPECT_EQ(*constant, &std::get<pt::Constant>(fn(view, 2).body.nodes.at(2)));
}

TEST_F(TestTreePath, EditsThroughTheLookupChangeTheTree) {
  pt::ParseTree tree = basicProgram();

  pt::Constant* constant = elementAt<pt::Constant>(tree, {2, 2});
  ASSERT_NE(constant, nullptr);
  constant->value = "9.0";

  EXPECT_EQ(std::get<pt::Constant>(fn(tree, 2).body.nodes.at(2)).value, "9.0");
}

TEST_F(TestTreePath, ReturnsNullForWrongKind) { EXPECT_EQ(elementAt<pt::Binary>(tree, {2, 2}), nullptr); }

TEST_F(TestTreePath, ReturnsNullForNotFound) {
  EXPECT_FALSE(elementAt(tree, {1, 3, 4}).has_value());
  EXPECT_FALSE(elementAt(tree, {99}).has_value());
  EXPECT_FALSE(elementAt(tree, {2, 99}).has_value());
}

TEST_F(TestTreePath, ReturnsNullForEmpty) { EXPECT_FALSE(elementAt(tree, {}).has_value()); }

TEST_F(TestTreePath, ABranchIsNotAnElement) { EXPECT_FALSE(elementAt(tree, {5, 1, THEN_BRANCH_ID}).has_value()); }
