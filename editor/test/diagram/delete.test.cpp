#include <algorithm>
#include <QPoint>
#include <QPointF>
#include <variant>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/core/scope_path.hpp"
#include "editor/diagram/binary.hpp"
#include "editor/diagram/comment.hpp"
#include "editor/diagram/conditional.hpp"
#include "editor/diagram/conduit.hpp"
#include "editor/diagram/constant.hpp"
#include "editor/diagram/function.hpp"
#include "editor/diagram/move_grip.hpp"
#include "editor/diagram/unary.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
using testutil::Interaction;
using testutil::routed;

namespace {
  fluir::pt::Block& bodyOf(fluir::pt::ParseTree& tree, fluir::ID function) {
    return std::get<fluir::pt::FunctionDecl>(tree.declarations.at(function)).body;
  }

  void dropSink(fluir::pt::Conduit& conduit, fluir::ID target) {
    std::erase_if(conduit.children, [target](const auto& output) { return output.target == target; });
  }

  void selectAndDelete(Interaction& h, const diagram::FluirNode& node) {
    h.select(node);
    h.key(Qt::Key_Delete);
    testutil::flushQueued();
  }

}  // namespace

TEST(TestDelete, ANodeTakesTheConduitsLeftWithNoSinks) {
  Interaction h("read/simple_binary_expr.fl");
  fluir::pt::ParseTree expected = h.tree();
  bodyOf(expected, 1).nodes.erase(1);
  bodyOf(expected, 1).conduits.clear();

  selectAndDelete(h, h.find<diagram::Binary>(1));
  testutil::flushQueued();

  EXPECT_EQ(h.tree(), expected);
}

TEST(TestDelete, ASourceTakesItsConduits) {
  Interaction h("interaction/fan_out.fl");
  fluir::pt::ParseTree expected = h.tree();
  bodyOf(expected, 1).nodes.erase(1);
  bodyOf(expected, 1).conduits.erase(4);

  selectAndDelete(h, h.find<diagram::Constant>(1));
  testutil::flushQueued();

  EXPECT_EQ(h.tree(), expected);
}

TEST(TestDelete, ASinkLeavesItsConduitsOtherSinks) {
  Interaction h("interaction/fan_out.fl");
  fluir::pt::ParseTree expected = h.tree();
  bodyOf(expected, 1).nodes.erase(3);
  dropSink(bodyOf(expected, 1).conduits.at(4), 3);

  selectAndDelete(h, h.find<diagram::Unary>(3));
  testutil::flushQueued();

  EXPECT_EQ(h.tree(), expected);
  EXPECT_TRUE(routed(h.find<diagram::Conduit>(4)));
}

TEST(TestDelete, ASinkTakesAConduitLeftWithNoSinks) {
  Interaction h("interaction/fan_out.fl");
  fluir::pt::ParseTree expected = h.tree();
  bodyOf(expected, 1).nodes.erase(2);
  bodyOf(expected, 1).conduits.erase(6);
  dropSink(bodyOf(expected, 1).conduits.at(4), 2);

  selectAndDelete(h, h.find<diagram::Binary>(2));
  testutil::flushQueued();

  EXPECT_EQ(h.tree(), expected);
}

TEST(TestDelete, ASelectedConduitGoesAlone) {
  Interaction h("interaction/fan_out.fl");
  fluir::pt::ParseTree expected = h.tree();
  bodyOf(expected, 1).conduits.erase(6);

  h.click(h.aim(h.find<diagram::Conduit>(6)));
  h.key(Qt::Key_Delete);
  testutil::flushQueued();

  EXPECT_EQ(h.tree(), expected);
}

TEST(TestDelete, AConditionalTakesItsBranches) {
  Interaction h("write/conditional_with_port.fl");
  fluir::pt::ParseTree expected = h.tree();
  bodyOf(expected, 1).nodes.erase(2);
  auto& conditional = h.find<diagram::Conditional>(2);
  const QRectF frame = conditional.sceneBoundingRect();

  h.click(h.aim(conditional, QPointF(0, h.ctx().layout.headerH() / 2 - frame.height() / 2)));
  h.key(Qt::Key_Delete);
  testutil::flushQueued();

  EXPECT_EQ(h.tree(), expected);
}

TEST(TestDelete, AFunctionTakesItsDeclaration) {
  Interaction h("read/multiple_empty_functions.fl");
  fluir::pt::ParseTree expected = h.tree();
  expected.declarations.erase(7);

  selectAndDelete(h, h.find<diagram::Function>(7));
  testutil::flushQueued();

  EXPECT_EQ(h.tree(), expected);
}

TEST(TestDelete, ATopLevelCommentGoes) {
  Interaction h("read/top_level_comment_only.fl");

  selectAndDelete(h, h.find<diagram::Comment>(1));
  testutil::flushQueued();

  EXPECT_TRUE(h.tree().declarations.empty());
}

TEST(TestDelete, NothingSelectedDeletesNothing) {
  Interaction h("interaction/fan_out.fl");
  const fluir::pt::ParseTree before = h.tree();

  h.key(Qt::Key_Delete);
  testutil::flushQueued();

  EXPECT_EQ(h.tree(), before);
  EXPECT_EQ(h.stack().count(), 0);
}

TEST(TestDelete, OneDeleteIsOneUndoableCommand) {
  Interaction h("interaction/fan_out.fl");
  const fluir::pt::ParseTree before = h.tree();
  selectAndDelete(h, h.find<diagram::Binary>(2));
  testutil::flushQueued();
  const fluir::pt::ParseTree after = h.tree();

  ASSERT_EQ(h.stack().count(), 1);
  h.stack().undo();
  testutil::flushQueued();
  EXPECT_EQ(h.tree(), before);
  for (const diagram::Conduit* conduit : testutil::all<diagram::Conduit>(h.scene())) {
    EXPECT_TRUE(routed(*conduit)) << "conduit " << conduit->id();
  }
  h.stack().redo();
  testutil::flushQueued();
  EXPECT_EQ(h.tree(), after);
}

// Earlier commands name what was deleted, so they must still undo after the delete is undone.
TEST(TestDelete, UndoingADeleteLetsAnEarlierEditUndo) {
  Interaction h("interaction/fan_out.fl");
  const fluir::pt::ParseTree before = h.tree();
  auto& binary = h.find<diagram::Binary>(2);
  const QPoint grip = h.aim(*Interaction::directChildren<diagram::MoveGrip>(binary).at(0));
  h.drag(grip, h.by(grip, 2, 1));
  testutil::flushQueued();
  selectAndDelete(h, binary);
  testutil::flushQueued();
  ASSERT_EQ(h.stack().count(), 2);

  h.stack().undo();
  testutil::flushQueued();
  h.stack().undo();
  testutil::flushQueued();

  EXPECT_EQ(h.doc().tree(), before);
  EXPECT_EQ(h.tree(), before);
}

TEST(TestDelete, DeleteKeyDeletes) {
  Interaction h("interaction/fan_out.fl");
  const fluir::pt::ParseTree before = h.tree();
  fluir::pt::ParseTree expected = before;
  bodyOf(expected, 1).conduits.erase(6);
  h.click(h.aim(h.find<diagram::Conduit>(6)));

  h.key(Qt::Key_Delete);

  EXPECT_EQ(h.doc().tree(), expected);
  EXPECT_EQ(h.tree(), before);
  testutil::flushQueued();
  EXPECT_EQ(h.tree(), expected);
}

TEST(TestDelete, DeletesAConduitInsideABranch) {
  Interaction h("interaction/ported_conditional.fl");
  const fluir::FullID then{1, 2, fluir::editor::THEN_BRANCH_ID};
  fluir::pt::ParseTree expected = h.tree();
  fluir::editor::blockAt(expected, then)->conduits.erase(7);
  const auto conduits = Interaction::directChildren<diagram::Conduit>(*h.find<diagram::Conditional>(2).thenBranch());
  const auto conduit = std::ranges::find(conduits, fluir::ID{7}, &diagram::Conduit::id);
  ASSERT_NE(conduit, conduits.end());
  (*conduit)->setSelected(true);

  h.key(Qt::Key_Delete);
  testutil::flushQueued();

  EXPECT_EQ(h.tree(), expected);
}

TEST(TestDelete, DeleteConditionalThenUndoRestoresAllContents) {
  Interaction h("interaction/ported_conditional.fl");
  const fluir::pt::ParseTree before = h.tree();
  selectAndDelete(h, h.find<diagram::Conditional>(2));
  ASSERT_TRUE(testutil::all<diagram::Conditional>(h.scene()).empty());

  h.stack().undo();
  testutil::flushQueued();

  EXPECT_EQ(h.doc().tree(), before);
  EXPECT_EQ(h.tree(), before);
  for (const diagram::Conduit* conduit : testutil::all<diagram::Conduit>(h.scene())) {
    EXPECT_TRUE(routed(*conduit)) << "conduit " << conduit->id();
  }
}
