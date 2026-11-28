#include "editor/diagram/sync.hpp"

#include <memory>
#include <string>
#include <utility>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/commands/delete_element.hpp"
#include "editor/core/scope_path.hpp"
#include "editor/diagram/binary.hpp"
#include "editor/diagram/call.hpp"
#include "editor/diagram/comment.hpp"
#include "editor/diagram/conditional.hpp"
#include "editor/diagram/conduit.hpp"
#include "editor/diagram/constant.hpp"
#include "editor/diagram/function.hpp"
#include "editor/diagram/shape/line_edit.hpp"
#include "editor/diagram/unary.hpp"
#include "editor/document/doc_command.hpp"
#include "editor/document/module_document.hpp"
#include "editor/document/tree_path.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace pt = fluir::pt;
namespace shape = fluir::editor::diagram::shape;
using fluir::editor::elementAt;
using testutil::all;
using testutil::flushQueued;
using testutil::Interaction;

namespace {
  /** The target field of the call. */
  shape::LineEdit& targetOf(const diagram::Call& call) {
    return *Interaction::directChildren<shape::LineEdit>(call).at(0);
  }

  /** The name of the call's target. */
  std::string targetName(const diagram::Call& call) { return targetOf(call).toPlainText().toStdString(); }

  /** Returns the item of type T with the given id from the scope, or null if no such item exists. */
  template <typename T>
  T* getChild(const diagram::Scope& scope, fluir::ID id) {
    for (T* child : Interaction::directChildren<T>(scope)) {
      if (child->id() == id) {
        return child;
      }
    }
    return nullptr;
  }

  /** Returns the total number of items of type T with the given id. */
  template <typename T>
  int count(Interaction& h, fluir::ID id) {
    int found = 0;
    for (const T* item : all<T>(h.scene())) {
      found += item->id() == id ? 1 : 0;
    }
    return found;
  }

  diagram::Terminal& outputOf(const QGraphicsItem& item, int index = 0) {
    return Interaction::terminalOf(item, true, index);
  }

  diagram::Terminal& inputOf(const QGraphicsItem& item, int index = 0) {
    return Interaction::terminalOf(item, false, index);
  }

  /** Returns the body of function with ID 1 */
  pt::Block& bodyOf(pt::ParseTree& tree) { return elementAt<pt::FunctionDecl>(tree, {1})->body; }

  /** Changes the ID of conduit at src to dest. */
  void changeConduitId(pt::Block& block, fluir::ID src, fluir::ID dest) {
    pt::Conduit conduit = block.conduits.at(src);
    conduit.id = dest;
    block.conduits.erase(src);
    block.conduits.emplace(dest, std::move(conduit));
  }

  pt::Constant newConstant(fluir::ID id) {
    return {
      .id = id, .location = {.x = 20, .y = 20, .width = 5, .height = 5}, .value = "1", .typeTag = pt::Constant::I32};
  }

  class EraseFromBody : public fluir::editor::DocCommand {
   public:
    explicit EraseFromBody(fluir::ID id) : id_(id) { }

    void execute(pt::ParseTree& tree) override { removed_ = body(tree).nodes.extract(id_); }
    void undo(pt::ParseTree& tree) override { body(tree).nodes.insert(std::move(removed_)); }

   private:
    static pt::Block& body(pt::ParseTree& tree) { return elementAt<pt::FunctionDecl>(tree, {1})->body; }

    fluir::ID id_;
    pt::Block::Nodes::node_type removed_;
  };
}  // namespace

TEST(TestSync, UpdatesALeafInAFunctionBody) {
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

TEST(TestSync, UpdatesATopLevelComment) {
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

TEST(TestSync, UpdatesALeafInsideABranch) {
  Interaction h("read/conditional_with_body.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  auto* thenConstant = getChild<diagram::Constant>(*conditional.thenBranch(), 2);
  auto* elseConstant = getChild<diagram::Constant>(*conditional.elseBranch(), 2);
  ASSERT_NE(nullptr, thenConstant);
  ASSERT_NE(nullptr, elseConstant);
  const auto elseBefore = elseConstant->data();
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Constant>(tree, {1, 2, fluir::editor::THEN_BRANCH_ID, 2});
  ASSERT_NE(nullptr, next);
  next->value = "9.5";

  diagram::sync(tree, h.scene());

  EXPECT_EQ(thenConstant, getChild<diagram::Constant>(*conditional.thenBranch(), 2));
  EXPECT_EQ(*next, thenConstant->data());
  EXPECT_EQ(elseBefore, elseConstant->data());
  EXPECT_EQ(&h.find<diagram::Conditional>(2), &conditional);
}

TEST(TestSync, UpdatesALeafInTheElseBranch) {
  Interaction h("read/conditional_with_body.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  auto* elseConstant = getChild<diagram::Constant>(*conditional.elseBranch(), 2);
  ASSERT_NE(nullptr, elseConstant);
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Constant>(tree, {1, 2, fluir::editor::ELSE_BRANCH_ID, 2});
  ASSERT_NE(nullptr, next);
  next->value = "9.5";

  diagram::sync(tree, h.scene());

  EXPECT_EQ(getChild<diagram::Constant>(*conditional.elseBranch(), 2), elseConstant);
  EXPECT_EQ(elseConstant->data(), *next);
}

TEST(TestSync, MovesAnUpdatedLeaf) {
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

TEST(TestSync, MovesAFunction) {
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

TEST(TestSync, MovesAConditional) {
  Interaction h("read/conditional_with_body.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  auto* thenConstant = getChild<diagram::Constant>(*conditional.thenBranch(), 2);
  auto* elseConstant = getChild<diagram::Constant>(*conditional.elseBranch(), 2);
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
  EXPECT_EQ(getChild<diagram::Constant>(*conditional.thenBranch(), 2), thenConstant);
  EXPECT_EQ(getChild<diagram::Constant>(*conditional.elseBranch(), 2), elseConstant);
}

TEST(TestSync, LeavesUntouchedLeavesAlone) {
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

TEST(TestSync, KeepsADraftInAnUntouchedField) {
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

TEST(TestSync, CreatesANodeAddedToAFunctionBody) {
  Interaction h("read/function_call.fl");
  auto& function = h.find<diagram::Function>(1);
  auto& other = h.find<diagram::Constant>(1);
  pt::ParseTree tree = h.tree();
  auto* fn = elementAt<pt::FunctionDecl>(tree, {1});
  ASSERT_NE(nullptr, fn);
  const pt::Constant added = newConstant(90);
  fn->body.nodes.emplace(added.id, added);

  diagram::sync(tree, h.scene());

  const auto* created = getChild<diagram::Constant>(*function.body(), 90);
  ASSERT_NE(nullptr, created);
  EXPECT_EQ(added, created->data());
  EXPECT_EQ(&other, &h.find<diagram::Constant>(1));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, CreatesANodeInsideABranch) {
  Interaction h("read/conditional_with_body.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Conditional>(tree, {1, 2});
  ASSERT_NE(nullptr, next);
  next->thenScope->nodes.emplace(90, newConstant(90));

  diagram::sync(tree, h.scene());

  EXPECT_NE(nullptr, getChild<diagram::Constant>(*conditional.thenBranch(), 90));
  EXPECT_EQ(nullptr, getChild<diagram::Constant>(*conditional.elseBranch(), 90));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, CreatesATopLevelComment) {
  Interaction h("read/function_call.fl");
  pt::ParseTree tree = h.tree();
  const pt::Comment added{.id = 90, .location = {.x = 200, .y = 5, .width = 20, .height = 10}, .text = "new"};
  tree.declarations.emplace(added.id, added);

  diagram::sync(tree, h.scene());

  ASSERT_EQ(1, count<diagram::Comment>(h, 90));
  EXPECT_EQ(added, h.find<diagram::Comment>(90).data());
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, CreatesATopLevelFunction) {
  Interaction h("read/function_call.fl");
  pt::ParseTree tree = h.tree();
  pt::FunctionDecl added{.id = 90, .location = {.x = 200, .y = 5, .width = 50, .height = 50}, .name = "added"};
  added.body.nodes.emplace(1, newConstant(1));
  tree.declarations.emplace(added.id, added);

  diagram::sync(tree, h.scene());

  ASSERT_EQ(1, count<diagram::Function>(h, 90));
  EXPECT_NE(nullptr, getChild<diagram::Constant>(*h.find<diagram::Function>(90).body(), 1));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, CreatesAConditionalWithChildren) {
  Interaction h("read/function_call.fl");
  pt::ParseTree tree = h.tree();
  auto* fn = elementAt<pt::FunctionDecl>(tree, {1});
  ASSERT_NE(nullptr, fn);
  pt::Conditional added{.id = 90,
                        .location = {.x = 20, .y = 20, .width = 100, .height = 100},
                        .condition = {.innerId = 1, .y = 5},
                        .inputs = {},
                        .outputs = {},
                        .thenScope = xyz::indirect<pt::Block>{},
                        .elseScope = xyz::indirect<pt::Block>{}};
  added.thenScope->nodes.emplace(2, newConstant(2));
  fn->body.nodes.emplace(added.id, added);

  diagram::sync(tree, h.scene());

  ASSERT_EQ(1, count<diagram::Conditional>(h, 90));
  EXPECT_NE(nullptr, getChild<diagram::Constant>(*h.find<diagram::Conditional>(90).thenBranch(), 2));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, RemovesANodeMissingFromTheTree) {
  Interaction h("read/conditional_with_body.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  const diagram::Scope& branch = *conditional.thenBranch();
  auto* binary = getChild<diagram::Binary>(branch, 16);
  auto* constant = getChild<diagram::Constant>(branch, 2);
  ASSERT_NE(nullptr, getChild<diagram::Constant>(branch, 3));
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Conditional>(tree, {1, 2});
  ASSERT_NE(nullptr, next);
  next->thenScope->nodes.erase(3);

  diagram::sync(tree, h.scene());

  EXPECT_EQ(nullptr, getChild<diagram::Constant>(branch, 3));
  EXPECT_EQ(binary, getChild<diagram::Binary>(branch, 16));
  EXPECT_EQ(constant, getChild<diagram::Constant>(branch, 2));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, RemovesATopLevelDeclaration) {
  Interaction h("read/mixed_comments.fl");
  ASSERT_EQ(1, count<diagram::Comment>(h, 2));
  pt::ParseTree tree = h.tree();
  tree.declarations.erase(2);

  diagram::sync(tree, h.scene());

  EXPECT_EQ(0, count<diagram::Comment>(h, 2));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, RemovesAContainerWithItsContents) {
  Interaction h("read/conditional_with_body.fl");
  pt::ParseTree tree = h.tree();
  auto* fn = elementAt<pt::FunctionDecl>(tree, {1});
  ASSERT_NE(nullptr, fn);
  fn->body.nodes.erase(2);

  diagram::sync(tree, h.scene());

  EXPECT_EQ(0, count<diagram::Conditional>(h, 2));
  EXPECT_EQ(0, count<diagram::Binary>(h, 16));
  EXPECT_EQ(0, count<diagram::Constant>(h, 15));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, ReplacesAnItemOfAnotherKind) {
  Interaction h("read/conditional_with_body.fl");
  pt::ParseTree tree = h.tree();
  auto* fn = elementAt<pt::FunctionDecl>(tree, {1});
  ASSERT_NE(nullptr, fn);
  const pt::Comment replacement{.id = 1, .location = {.x = 6, .y = 10, .width = 8, .height = 5}, .text = "swapped"};
  fn->body.nodes.insert_or_assign(1, replacement);

  diagram::sync(tree, h.scene());

  EXPECT_EQ(0, count<diagram::Constant>(h, 1));
  ASSERT_EQ(1, count<diagram::Comment>(h, 1));
  EXPECT_EQ(replacement, h.find<diagram::Comment>(1).data());
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, RemovalWaitsForTheQueuedSync) {
  Interaction h("read/conditional_with_body.fl");
  const pt::Constant before = h.find<diagram::Constant>(1).data();

  h.doc().push(std::make_unique<EraseFromBody>(1));

  EXPECT_EQ(1, count<diagram::Constant>(h, 1));
  flushQueued();
  EXPECT_EQ(0, count<diagram::Constant>(h, 1));

  h.doc().undo();
  flushQueued();

  ASSERT_EQ(1, count<diagram::Constant>(h, 1));
  EXPECT_EQ(before, h.find<diagram::Constant>(1).data());
}

TEST(TestSync, CreatesConduitThatWasAdded) {
  Interaction h("read/simple_binary_expr.fl");
  pt::ParseTree tree = h.tree();
  changeConduitId(bodyOf(tree), 5, 6);

  diagram::sync(tree, h.scene());

  EXPECT_EQ(0, count<diagram::Conduit>(h, 5));
  ASSERT_EQ(1, count<diagram::Conduit>(h, 6));
  const auto& conduit = h.find<diagram::Conduit>(6);
  EXPECT_EQ(&outputOf(h.find<diagram::Constant>(3)), conduit.source());
  EXPECT_EQ(std::vector{&inputOf(h.find<diagram::Binary>(1), 1)}, conduit.sinks());
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, RemovesConduitThatWasDeleted) {
  Interaction h("read/simple_binary_expr.fl");
  const diagram::Terminal& source = outputOf(h.find<diagram::Constant>(3));
  const diagram::Terminal& sink = inputOf(h.find<diagram::Binary>(1), 1);
  ASSERT_TRUE(source.feeds(sink));
  pt::ParseTree tree = h.tree();
  bodyOf(tree).conduits.erase(5);

  diagram::sync(tree, h.scene());

  EXPECT_EQ(0, count<diagram::Conduit>(h, 5));
  EXPECT_FALSE(source.feeds(sink));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, RewiresConduitThatWasChanged) {
  Interaction h("read/simple_binary_expr.fl");
  auto& conduit = h.find<diagram::Conduit>(4);
  auto& binary = h.find<diagram::Binary>(1);
  const diagram::Terminal& two = outputOf(h.find<diagram::Constant>(2));
  pt::ParseTree tree = h.tree();
  bodyOf(tree).conduits.erase(5);
  bodyOf(tree).conduits.at(4).children = {{.target = 1, .index = 0}, {.target = 1, .index = 1}};

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&conduit, &h.find<diagram::Conduit>(4));
  EXPECT_EQ((std::vector{&inputOf(binary, 0), &inputOf(binary, 1)}), conduit.sinks());
  EXPECT_EQ(tree, h.tree());

  bodyOf(tree).conduits.at(4).input = 3;
  bodyOf(tree).conduits.at(4).children = {{.target = 1, .index = 1}};

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&conduit, &h.find<diagram::Conduit>(4));
  EXPECT_EQ(&outputOf(h.find<diagram::Constant>(3)), conduit.source());
  EXPECT_EQ(std::vector{&inputOf(binary, 1)}, conduit.sinks());
  EXPECT_FALSE(two.feeds(inputOf(binary, 0)));
  EXPECT_FALSE(two.feeds(inputOf(binary, 1)));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, SyncsConduitsInsideBranch) {
  Interaction h("read/conditional_with_body.fl");
  const diagram::Scope& branch = *h.find<diagram::Conditional>(2).elseBranch();
  ASSERT_NE(nullptr, getChild<diagram::Conduit>(branch, 7));
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Conditional>(tree, {1, 2});
  ASSERT_NE(nullptr, next);
  changeConduitId(*next->elseScope, 7, 20);

  diagram::sync(tree, h.scene());

  EXPECT_EQ(nullptr, getChild<diagram::Conduit>(branch, 7));
  const auto* conduit = getChild<diagram::Conduit>(branch, 20);
  ASSERT_NE(nullptr, conduit);
  EXPECT_EQ(&outputOf(*getChild<diagram::Constant>(branch, 15)), conduit->source());
  EXPECT_EQ(std::vector{&inputOf(*getChild<diagram::Binary>(branch, 3))}, conduit->sinks());
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, HandlesRecreatedEndpoint) {
  Interaction h("read/simple_binary_expr.fl");
  pt::ParseTree tree = h.tree();
  const pt::Unary replacement{
    .id = 2, .location = {.x = 2, .y = 2, .z = 1, .width = 9, .height = 5}, .op = fluir::Operator::MINUS};
  bodyOf(tree).nodes.insert_or_assign(2, replacement);

  diagram::sync(tree, h.scene());

  ASSERT_EQ(1, count<diagram::Conduit>(h, 4));
  const auto& conduit = h.find<diagram::Conduit>(4);
  EXPECT_EQ(&outputOf(h.find<diagram::Unary>(2)), conduit.source());
  EXPECT_EQ(std::vector{&inputOf(h.find<diagram::Binary>(1))}, conduit.sinks());
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, RemovesConduitsOfRemovedNode) {
  Interaction h("read/simple_binary_expr.fl");
  pt::ParseTree tree = h.tree();
  bodyOf(tree).nodes.erase(3);
  bodyOf(tree).conduits.erase(5);

  diagram::sync(tree, h.scene());

  EXPECT_EQ(0, count<diagram::Constant>(h, 3));
  EXPECT_EQ(0, count<diagram::Conduit>(h, 5));
  EXPECT_EQ(tree, h.tree());

  elementAt<pt::Binary>(tree, {1, 1})->location.x += 5;
  diagram::sync(tree, h.scene());

  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, DeleteAndUndoWork) {
  Interaction h("read/simple_binary_expr.fl");
  const pt::ParseTree original = h.tree();

  h.doc().push(std::make_unique<fluir::editor::DeleteElement>(fluir::FullID{1, 3}));
  flushQueued();

  EXPECT_EQ(0, count<diagram::Constant>(h, 3));
  EXPECT_EQ(0, count<diagram::Conduit>(h, 5));
  EXPECT_EQ(h.doc().tree(), h.tree());

  h.doc().undo();
  flushQueued();

  ASSERT_EQ(1, count<diagram::Conduit>(h, 5));
  EXPECT_EQ(&outputOf(h.find<diagram::Constant>(3)), h.find<diagram::Conduit>(5).source());
  EXPECT_EQ(original, h.tree());
}
