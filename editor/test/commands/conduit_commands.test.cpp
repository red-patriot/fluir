#include <stdexcept>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "document/programs.hpp"
#include "editor/commands/add_conduit.hpp"
#include "editor/commands/delete_conduit.hpp"
#include "editor/core/scope_path.hpp"

namespace pt = fluir::pt;
using fluir::editor::AddConduit;
using fluir::editor::blockAt;
using fluir::editor::DeleteConduit;
using fluir::editor::ELSE_BRANCH_ID;
using fluir::editor::THEN_BRANCH_ID;

namespace {

  /** Returns a new conduit with ID 40 from source output 0 to sinks input 0. */
  pt::Conduit newConduit(fluir::ID source, fluir::ID sink) {
    return {.id = 40, .input = source, .index = 0, .children = {{.target = sink, .index = 0}}};
  }

}  // namespace

class TestAddConduit : public ::testing::Test {
 public:
  const pt::ParseTree original = fluir::editor::test::basicProgram();
  const pt::ParseTree wired = fluir::editor::test::wiredProgram();
  pt::ParseTree expected = original;
  pt::ParseTree tree = original;
};

TEST_F(TestAddConduit, AddsConduitToFunctionBody) {
  blockAt(expected, {2})->conduits.emplace(40, newConduit(2, 1));
  AddConduit uut({2}, newConduit(2, 1));

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, original);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);
}

TEST_F(TestAddConduit, AddsConduitInsideBranch) {
  const pt::Block elseBefore = *blockAt(expected, {5, 1, ELSE_BRANCH_ID});
  blockAt(expected, {5, 1, THEN_BRANCH_ID})->conduits.emplace(40, newConduit(2, 1));
  AddConduit uut({5, 1, THEN_BRANCH_ID}, newConduit(2, 1));

  uut.execute(tree);
  EXPECT_EQ(tree, expected);
  EXPECT_EQ(*blockAt(tree, {5, 1, ELSE_BRANCH_ID}), elseBefore);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

TEST_F(TestAddConduit, CutsFeedOfFedSink) {
  tree = wired;
  expected = wired;
  blockAt(expected, {2})->conduits.at(31).children = {{.target = 1, .index = 1}};
  blockAt(expected, {2})->conduits.emplace(40, newConduit(2, 4));
  AddConduit uut({2}, newConduit(2, 4));

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, wired);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);
}

TEST_F(TestAddConduit, RemovesConduitLeftEmpty) {
  tree = wired;
  expected = wired;
  blockAt(expected, {2})->conduits.erase(30);
  blockAt(expected, {2})->conduits.emplace(40, newConduit(3, 1));
  AddConduit uut({2}, newConduit(3, 1));

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, wired);
}

TEST_F(TestAddConduit, ThrowsOnIdAlreadyInScope) {
  tree = wired;
  pt::Conduit taken = newConduit(2, 4);
  taken.id = 30;
  AddConduit uut({2}, taken);

  EXPECT_THROW(uut.execute(tree), std::logic_error);
  EXPECT_EQ(tree, wired);
}

TEST_F(TestAddConduit, IgnoresMissingScope) {
  AddConduit uut({99}, newConduit(2, 1));

  uut.execute(tree);
  EXPECT_EQ(tree, original);

  uut.undo(tree);
  EXPECT_EQ(tree, original);
}

class TestDeleteConduit : public ::testing::Test {
 public:
  const pt::ParseTree wired = fluir::editor::test::wiredProgram();
  pt::ParseTree expected = wired;
  pt::ParseTree tree = wired;
};

TEST_F(TestDeleteConduit, DeletesConduit) {
  blockAt(expected, {2})->conduits.erase(31);
  DeleteConduit uut({2, 31});

  uut.execute(tree);
  EXPECT_EQ(tree, expected);

  uut.undo(tree);
  EXPECT_EQ(tree, wired);

  uut.execute(tree);
  EXPECT_EQ(tree, expected);
}

TEST_F(TestDeleteConduit, IgnoresMissingPath) {
  for (const fluir::FullID& path : {fluir::FullID{2, 99}, fluir::FullID{99, 30}}) {
    DeleteConduit uut(path);

    uut.execute(tree);
    EXPECT_EQ(tree, wired);

    uut.undo(tree);
    EXPECT_EQ(tree, wired);
  }
}
