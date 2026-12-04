#include "editor/commands/set_location.hpp"

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "document/programs.hpp"
#include "editor/core/scope_path.hpp"
#include "editor/document/tree_path.hpp"

namespace pt = fluir::pt;
using fluir::FlowGraphLocation;
using fluir::editor::elementAt;
using fluir::editor::SetLocation;
using fluir::editor::THEN_BRANCH_ID;

class TestSetLocation : public ::testing::Test {
 public:
  const pt::ParseTree original = fluir::editor::test::basicProgram();
  pt::ParseTree expected = original;
  pt::ParseTree tree = original;
  const FlowGraphLocation location{.x = 1, .y = 2, .z = 3, .width = 4, .height = 5};
};

TEST_F(TestSetLocation, SetsFunctionLocation) {
  elementAt<pt::FunctionDecl>(expected, {2})->location = location;
  SetLocation uut({2}, location);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestSetLocation, SetsNodeLocation) {
  elementAt<pt::Constant>(expected, {2, 2})->location = location;
  SetLocation uut({2, 2}, location);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestSetLocation, SetsTopLevelCommentLocation) {
  elementAt<pt::Comment>(expected, {10})->location = location;
  SetLocation uut({10}, location);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestSetLocation, SetsConditionalLocation) {
  elementAt<pt::Conditional>(expected, {5, 1})->location = location;
  SetLocation uut({5, 1}, location);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestSetLocation, SetsNodeInsideBranch) {
  elementAt<pt::Constant>(expected, {5, 1, THEN_BRANCH_ID, 2})->location = location;
  SetLocation uut({5, 1, THEN_BRANCH_ID, 2}, location);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestSetLocation, RedoSetsLocationAgain) {
  elementAt<pt::Comment>(expected, {10})->location = location;
  SetLocation uut({10}, location);

  uut.execute(tree);
  uut.undo(tree);
  uut.execute(tree);

  EXPECT_EQ(tree, expected);
}

TEST_F(TestSetLocation, IgnoresMissingElement) {
  SetLocation uut({2, 99}, location);

  uut.execute(tree);

  EXPECT_EQ(tree, original);
}
