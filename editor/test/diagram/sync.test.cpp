#include "editor/diagram/sync.hpp"

#include <string>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/core/scope_path.hpp"
#include "editor/diagram/call.hpp"
#include "editor/diagram/comment.hpp"
#include "editor/diagram/conditional.hpp"
#include "editor/diagram/constant.hpp"
#include "editor/diagram/function.hpp"
#include "editor/diagram/shape/line_edit.hpp"
#include "editor/document/tree_path.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace pt = fluir::pt;
namespace shape = fluir::editor::diagram::shape;
using fluir::editor::elementAt;
using testutil::Interaction;

namespace {
  /** The target field of the call. */
  shape::LineEdit& targetOf(const diagram::Call& call) {
    return *Interaction::directChildren<shape::LineEdit>(call).at(0);
  }

  /** The name of the call's target. */
  std::string targetName(const diagram::Call& call) { return targetOf(call).toPlainText().toStdString(); }

  /** The constant with `id` directly inside `scope`. */
  diagram::Constant* getConstant(const diagram::Scope& scope, fluir::ID id) {
    for (QGraphicsItem* child : scope.childItems()) {
      auto* constant = dynamic_cast<diagram::Constant*>(child);
      if (constant != nullptr && constant->id() == id) {
        return constant;
      }
    }
    return nullptr;
  }
}  // namespace

TEST(Sync, UpdatesALeafInAFunctionBody) {
  Interaction h("read/function_call.fl");
  auto& call = h.find<diagram::Call>(3);
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Call>(tree, {1, 3});
  ASSERT_NE(next, nullptr);
  next->target = "sub";

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&h.find<diagram::Call>(3), &call);
  EXPECT_EQ(call.data(), *next);
  EXPECT_EQ(targetName(call), "sub");
}

TEST(Sync, UpdatesATopLevelComment) {
  Interaction h("read/top_level_comment_only.fl");
  auto& comment = h.find<diagram::Comment>(1);
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Comment>(tree, {1});
  ASSERT_NE(next, nullptr);
  next->text = "goodbye";

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&h.find<diagram::Comment>(1), &comment);
  EXPECT_EQ(comment.data(), *next);
}

TEST(Sync, UpdatesALeafInsideABranch) {
  Interaction h("read/conditional_with_body.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  auto* thenConstant = getConstant(*conditional.thenBranch(), 2);
  auto* elseConstant = getConstant(*conditional.elseBranch(), 2);
  ASSERT_NE(nullptr, thenConstant);
  ASSERT_NE(nullptr, elseConstant);
  const auto elseBefore = elseConstant->data();
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Constant>(tree, {1, 2, fluir::editor::THEN_BRANCH_ID, 2});
  ASSERT_NE(nullptr, next);
  next->value = "9.5";

  diagram::sync(tree, h.scene());

  EXPECT_EQ(thenConstant, getConstant(*conditional.thenBranch(), 2));
  EXPECT_EQ(*next, thenConstant->data());
  EXPECT_EQ(elseBefore, elseConstant->data());
  EXPECT_EQ(&h.find<diagram::Conditional>(2), &conditional);
}

TEST(Sync, UpdatesALeafInTheElseBranch) {
  Interaction h("read/conditional_with_body.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  auto* elseConstant = getConstant(*conditional.elseBranch(), 2);
  ASSERT_NE(nullptr, elseConstant);
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Constant>(tree, {1, 2, fluir::editor::ELSE_BRANCH_ID, 2});
  ASSERT_NE(nullptr, next);
  next->value = "9.5";

  diagram::sync(tree, h.scene());

  EXPECT_EQ(getConstant(*conditional.elseBranch(), 2), elseConstant);
  EXPECT_EQ(elseConstant->data(), *next);
}

TEST(Sync, MovesAnUpdatedLeaf) {
  Interaction h("read/function_call.fl");
  auto& constant = h.find<diagram::Constant>(1);
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Constant>(tree, {1, 1});
  ASSERT_NE(next, nullptr);
  next->location.x += 7;
  next->location.y += 3;

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&h.find<diagram::Constant>(1), &constant);
  EXPECT_EQ(constant.data(), *next);
  EXPECT_EQ(constant.pos(), QPointF(next->location.x * h.unit(), next->location.y * h.unit()));
}

TEST(Sync, MovesAFunction) {
  Interaction h("read/function_call.fl");
  auto& function = h.find<diagram::Function>(1);
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::FunctionDecl>(tree, {1});
  ASSERT_NE(next, nullptr);
  next->location.x += 7;
  next->location.y += 3;
  next->location.width += 2;
  next->location.height += 1;

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&h.find<diagram::Function>(1), &function);
  EXPECT_EQ(function.location(), next->location);
  EXPECT_EQ(function.pos(), QPointF(next->location.x * h.unit(), next->location.y * h.unit()));
}

TEST(Sync, MovesAConditional) {
  Interaction h("read/conditional_with_body.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  auto* thenConstant = getConstant(*conditional.thenBranch(), 2);
  auto* elseConstant = getConstant(*conditional.elseBranch(), 2);
  ASSERT_NE(nullptr, thenConstant);
  ASSERT_NE(nullptr, elseConstant);
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Conditional>(tree, {1, 2});
  ASSERT_NE(nullptr, next);
  next->location.x += 7;
  next->location.y += 3;
  next->location.width += 2;
  next->location.height += 1;

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&h.find<diagram::Conditional>(2), &conditional);
  EXPECT_EQ(conditional.location(), next->location);
  EXPECT_EQ(conditional.pos(), QPointF(next->location.x * h.unit(), next->location.y * h.unit()));
  EXPECT_EQ(getConstant(*conditional.thenBranch(), 2), thenConstant);
  EXPECT_EQ(getConstant(*conditional.elseBranch(), 2), elseConstant);
}

TEST(Sync, LeavesUntouchedLeavesAlone) {
  Interaction h("read/function_call.fl");
  auto& other = h.find<diagram::Constant>(2);
  const pt::Constant before = other.data();
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Constant>(tree, {1, 1});
  ASSERT_NE(next, nullptr);
  next->value = "99";

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&h.find<diagram::Constant>(2), &other);
  EXPECT_EQ(other.data(), before);
}

TEST(Sync, KeepsADraftInAnUntouchedField) {
  Interaction h("read/function_call.fl");
  auto& drafted = h.find<diagram::Call>(3);
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Constant>(tree, {1, 1});
  ASSERT_NE(next, nullptr);
  next->value = "99";
  h.typeInto(targetOf(drafted), "draft");
  ASSERT_EQ(targetName(drafted), "draft");

  diagram::sync(tree, h.scene());

  EXPECT_EQ(targetName(drafted), "draft");
}

TEST(Sync, SkipsAnIdWithNoItem) {
  Interaction h("read/function_call.fl");
  const pt::ParseTree before = h.tree();
  pt::ParseTree tree = before;
  auto* fn = elementAt<pt::FunctionDecl>(tree, {1});
  ASSERT_NE(fn, nullptr);
  fn->body.nodes.emplace(
    90, pt::Constant{.id = 90, .location = {.width = 5, .height = 5}, .value = "1", .typeTag = pt::Constant::I32});

  diagram::sync(tree, h.scene());

  EXPECT_EQ(h.tree(), before);
}
