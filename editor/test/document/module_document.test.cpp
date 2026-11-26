#include "editor/document/module_document.hpp"

#include <memory>
#include <QSignalSpy>
#include <QUndoCommand>
#include <utility>

#include <gtest/gtest.h>

#include "document/programs.hpp"
#include "editor/document/tree_path.hpp"

namespace pt = fluir::pt;
using fluir::editor::DocCommand;
using fluir::editor::elementAt;
using fluir::editor::ModuleDocument;
using fluir::editor::test::basicProgram;

namespace {
  /** Appends "!" to comment {2,20}. */
  class Shout : public DocCommand {
   public:
    void execute(pt::ParseTree& tree) override { elementAt<pt::Comment>(tree, {2, 20})->text += "!"; }
    void undo(pt::ParseTree& tree) override { elementAt<pt::Comment>(tree, {2, 20})->text.pop_back(); }
  };

  /** A legacy command: moves the stack without touching the tree. */
  struct Legacy : QUndoCommand { };

  std::string noteText(const ModuleDocument& doc) { return elementAt<pt::Comment>(doc.tree(), {2, 20})->text; }
}  // namespace

class TestModuleDocument : public ::testing::Test {
 public:
  ModuleDocument doc{basicProgram()};
};

TEST_F(TestModuleDocument, HoldsTheTreeItWasGiven) { EXPECT_EQ(doc.tree(), basicProgram()); }  // TODO DM

TEST_F(TestModuleDocument, PushRunsTheCommand) {
  doc.push(std::make_unique<Shout>());
  EXPECT_EQ(noteText(doc), "note!");
}

TEST_F(TestModuleDocument, UndoUndoesTheTopCommand) {
  doc.push(std::make_unique<Shout>());
  doc.undo();
  EXPECT_EQ(doc.tree(), basicProgram());
}

TEST_F(TestModuleDocument, RedoRedoesTheCommand) {
  doc.push(std::make_unique<Shout>());
  doc.undo();
  doc.redo();
  EXPECT_EQ(noteText(doc), "note!");
}

TEST_F(TestModuleDocument, PushGoesOnTheUndoStack) {  // TODO DM
  doc.push(std::make_unique<Shout>());
  EXPECT_EQ(doc.undoStack().count(), 1);
}

TEST_F(TestModuleDocument, ChangedOncePerPushUndoAndRedo) {
  QSignalSpy spy(&doc, &ModuleDocument::changed);
  doc.push(std::make_unique<Shout>());
  EXPECT_EQ(spy.count(), 1);
  doc.undo();
  EXPECT_EQ(spy.count(), 2);
  doc.redo();
  EXPECT_EQ(spy.count(), 3);
}

TEST_F(TestModuleDocument, DocCommandsDoNotEmitLegacyChanged) {
  QSignalSpy spy(&doc, &ModuleDocument::legacyChanged);
  doc.push(std::make_unique<Shout>());
  doc.undo();
  doc.redo();
  EXPECT_EQ(spy.count(), 0);
}

TEST_F(TestModuleDocument, LegacyCommandsEmitOnlyLegacyChanged) {
  QSignalSpy legacy(&doc, &ModuleDocument::legacyChanged);
  QSignalSpy changed(&doc, &ModuleDocument::changed);
  doc.undoStack().push(new Legacy);
  EXPECT_EQ(legacy.count(), 1);
  doc.undo();
  EXPECT_EQ(legacy.count(), 2);
  doc.redo();
  EXPECT_EQ(legacy.count(), 3);
  EXPECT_EQ(changed.count(), 0);
}

TEST_F(TestModuleDocument, EachMoveIsSignalledByItsOwnKind) {
  doc.undoStack().push(new Legacy);
  doc.push(std::make_unique<Shout>());
  QSignalSpy legacy(&doc, &ModuleDocument::legacyChanged);
  QSignalSpy changed(&doc, &ModuleDocument::changed);

  doc.undo();
  EXPECT_EQ(changed.count(), 1);
  EXPECT_EQ(legacy.count(), 0);

  doc.undo();
  EXPECT_EQ(changed.count(), 1);
  EXPECT_EQ(legacy.count(), 1);
}

TEST_F(TestModuleDocument, ReplaceTreeSwapsTheTree) {
  pt::ParseTree other;
  other.header.version.major = 9;
  ASSERT_NE(other, basicProgram());

  doc.replaceTree(other);

  EXPECT_EQ(doc.tree(), other);
}

TEST_F(TestModuleDocument, ReplaceTreeDoesNotEmitChanged) {
  QSignalSpy spy(&doc, &ModuleDocument::changed);

  doc.replaceTree(pt::ParseTree{});

  EXPECT_EQ(spy.count(), 0);
}
