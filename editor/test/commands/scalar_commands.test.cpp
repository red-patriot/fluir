#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "document/programs.hpp"
#include "editor/commands/set_call_arg_name.hpp"
#include "editor/commands/set_call_target.hpp"
#include "editor/commands/set_comment_text.hpp"
#include "editor/commands/set_constant_value.hpp"
#include "editor/commands/set_operator.hpp"
#include "editor/core/scope_path.hpp"
#include "editor/document/tree_path.hpp"

namespace pt = fluir::pt;
using fluir::FullID;
using fluir::Operator;
using fluir::editor::elementAt;
using fluir::editor::SetCallArgName;
using fluir::editor::SetCallTarget;
using fluir::editor::SetCommentText;
using fluir::editor::SetConstantValue;
using fluir::editor::SetOperator;
using fluir::editor::THEN_BRANCH_ID;

namespace {
  pt::ParseTree programWithCall() {
    pt::ParseTree tree = fluir::editor::test::basicProgram();
    elementAt<pt::FunctionDecl>(tree, {2})->body.nodes.emplace(
      30,
      pt::Call{.id = 30,
               .location = {},
               .target = "add",
               ._return = std::nullopt,
               .arguments = {{.name = "lhs", .index = 0}, {.name = "rhs", .index = 1}}});
    return tree;
  }
}  // namespace

class TestScalarCommands : public ::testing::Test {
 public:
  const pt::ParseTree original = programWithCall();
  pt::ParseTree expected = original;
  pt::ParseTree tree = original;
};

TEST_F(TestScalarCommands, SetsConstantValue) {
  elementAt<pt::Constant>(expected, {2, 2})->value = "4.0";
  SetConstantValue uut({2, 2}, "4.0");

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetsCommentText) {
  elementAt<pt::Comment>(expected, {2, 20})->text = "changed";
  SetCommentText uut({2, 20}, "changed");

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetsTopLevelCommentText) {
  elementAt<pt::Comment>(expected, {10})->text = "changed";
  SetCommentText uut({10}, "changed");

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetsBinaryOperator) {
  elementAt<pt::Binary>(expected, {2, 1})->op = Operator::STAR;
  SetOperator uut({2, 1}, Operator::STAR);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetsUnaryOperator) {
  elementAt<pt::Unary>(expected, {3, 2})->op = Operator::BANG;
  SetOperator uut({3, 2}, Operator::BANG);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetsCallTarget) {
  elementAt<pt::Call>(expected, {2, 30})->target = "sub";
  SetCallTarget uut({2, 30}, "sub");

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetsCallArgName) {
  elementAt<pt::Call>(expected, {2, 30})->arguments[1].name = "other";
  SetCallArgName uut({2, 30}, 1, "other");

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetsNodeInsideBranch) {
  elementAt<pt::Constant>(expected, {5, 1, THEN_BRANCH_ID, 2})->value = "8.0";
  SetConstantValue uut({5, 1, THEN_BRANCH_ID, 2}, "8.0");

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, RedoSetsValueAgain) {
  elementAt<pt::Comment>(expected, {10})->text = "changed";
  SetCommentText uut({10}, "changed");

  uut.execute(tree);
  uut.undo(tree);
  uut.execute(tree);

  EXPECT_EQ(tree, expected);
}

TEST_F(TestScalarCommands, SetConstantValueIgnoresMissingNode) {
  SetConstantValue uut({2, 99}, "4.0");

  uut.execute(tree);

  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetConstantValueIgnoresNonConstant) {
  SetConstantValue uut({2, 20}, "4.0");

  uut.execute(tree);

  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetCommentTextIgnoresMissingNode) {
  SetCommentText uut({99}, "changed");

  uut.execute(tree);

  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetCommentTextIgnoresNonComment) {
  SetCommentText uut({2, 2}, "changed");

  uut.execute(tree);

  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetOperatorIgnoresMissingNode) {
  SetOperator uut({2, 99}, Operator::STAR);

  uut.execute(tree);

  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetOperatorIgnoresNonOperator) {
  SetOperator uut({2, 2}, Operator::STAR);

  uut.execute(tree);

  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetCallTargetIgnoresMissingNode) {
  SetCallTarget uut({2, 99}, "sub");

  uut.execute(tree);

  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetCallTargetIgnoresNonCall) {
  SetCallTarget uut({2, 2}, "sub");

  uut.execute(tree);

  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetCallArgNameIgnoresMissingNode) {
  SetCallArgName uut({2, 99}, 0, "other");

  uut.execute(tree);

  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetCallArgNameIgnoresNonCall) {
  SetCallArgName uut({2, 2}, 0, "other");

  uut.execute(tree);

  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetCallArgNameIgnoresIndexPastEnd) {
  SetCallArgName uut({2, 30}, 2, "other");

  uut.execute(tree);

  EXPECT_EQ(tree, original);
}

TEST_F(TestScalarCommands, SetCallArgNameIgnoresNegativeIndex) {
  SetCallArgName uut({2, 30}, -1, "other");

  uut.execute(tree);

  EXPECT_EQ(tree, original);
}
