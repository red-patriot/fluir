#include "editor/document/ids.hpp"

#include <variant>

#include <gtest/gtest.h>

#include "document/programs.hpp"
#include "editor/core/scope_path.hpp"

namespace pt = fluir::pt;
using fluir::ID;
using fluir::INVALID_ID;
using fluir::editor::blockAt;
using fluir::editor::ELSE_BRANCH_ID;
using fluir::editor::nextId;
using fluir::editor::THEN_BRANCH_ID;
using fluir::editor::test::basicProgram;
using fluir::editor::test::commentNode;

namespace {
  pt::FunctionDecl& fn(pt::ParseTree& tree, ID id) { return std::get<pt::FunctionDecl>(tree.declarations.at(id)); }
  pt::Conditional& cond(pt::ParseTree& tree) { return std::get<pt::Conditional>(fn(tree, 5).body.nodes.at(1)); }
}  // namespace

class TestNextId : public ::testing::Test {
 public:
  pt::ParseTree tree = basicProgram();
};

// TODO DM

TEST_F(TestNextId, TopLevelExceedsEveryDeclaration) { EXPECT_EQ(nextId(tree, {}), 11); }

TEST_F(TestNextId, EmptyBodyGetsAValidId) { EXPECT_NE(nextId(tree, {1}), INVALID_ID); }

TEST_F(TestNextId, BodyExceedsNodes) { EXPECT_EQ(nextId(tree, {2}), 21); }

TEST_F(TestNextId, BodyExceedsConduits) {
  fn(tree, 2).body.conduits.emplace(40, pt::Conduit{.id = 40, .input = 1, .index = 0, .children = {}});
  EXPECT_EQ(nextId(tree, {2}), 41);
}

TEST_F(TestNextId, BodyExceedsParameters) {
  fn(tree, 2).input = pt::FunctionInputBlock{.parameters = {{.id = 50, .name = "x", .typeName = "f64"}}};
  EXPECT_EQ(nextId(tree, {2}), 51);
}

TEST_F(TestNextId, BodyExceedsReturn) {
  fn(tree, 2).output = pt::FunctionOutputBlock{.ret = pt::FunctionReturn{.id = 60, .typeName = "f64"}};
  EXPECT_EQ(nextId(tree, {2}), 61);
}

TEST_F(TestNextId, BranchExceedsSiblingBranch) {
  cond(tree).elseScope->nodes.emplace(30, commentNode(30));
  EXPECT_EQ(nextId(tree, {5, 1, THEN_BRANCH_ID}), 31);
}

TEST_F(TestNextId, BranchExceedsConditionPort) {
  cond(tree).condition.innerId = 70;
  EXPECT_EQ(nextId(tree, {5, 1, ELSE_BRANCH_ID}), 71);
}

TEST_F(TestNextId, BranchExceedsInputPorts) {
  cond(tree).inputs.push_back({.innerId = 71, .y = 0});
  EXPECT_EQ(nextId(tree, {5, 1, THEN_BRANCH_ID}), 72);
}

TEST_F(TestNextId, BranchExceedsOutputPorts) {
  cond(tree).outputs.push_back({.innerId = 72, .y = 0});
  EXPECT_EQ(nextId(tree, {5, 1, ELSE_BRANCH_ID}), 73);
}

TEST_F(TestNextId, BadScopeIsInvalid) {
  EXPECT_EQ(nextId(tree, {99}), INVALID_ID);
  EXPECT_EQ(nextId(tree, {10}), INVALID_ID);
  EXPECT_EQ(nextId(tree, {5, 1}), INVALID_ID);
  EXPECT_EQ(nextId(tree, {5, 1, 3}), INVALID_ID);
}
