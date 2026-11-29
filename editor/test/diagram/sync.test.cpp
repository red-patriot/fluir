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
#include "editor/diagram/port.hpp"
#include "editor/diagram/shape/choice.hpp"
#include "editor/diagram/shape/line_edit.hpp"
#include "editor/diagram/unary.hpp"
#include "editor/document/doc_command.hpp"
#include "editor/document/module_document.hpp"
#include "editor/document/tree_path.hpp"
#include "editor/view/draw/conditional.hpp"
#include "editor/view/draw/function.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace draw = fluir::editor::draw;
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

  /** Returns the declaration of function with ID 1 */
  pt::FunctionDecl& declOf(pt::ParseTree& tree) { return *elementAt<pt::FunctionDecl>(tree, {1}); }

  /** Returns the name field of the function. */
  shape::LineEdit& nameFieldOf(const diagram::Function& function) {
    return *Interaction::directChildren<shape::LineEdit>(function).at(0);
  }

  std::string nameFieldText(const diagram::Function& function) {
    return nameFieldOf(function).toPlainText().toStdString();
  }

  /** The name shown on the given param. */
  std::string shownName(const diagram::Parameter& param) {
    return Interaction::directChildren<shape::LineEdit>(param).at(0)->toPlainText().toStdString();
  }

  /** The type shown on the parameter or return. */
  std::string shownType(const QGraphicsItem& part) {
    return Interaction::directChildren<shape::Choice>(part).at(0)->text().toStdString();
  }

  void expectParts(Interaction& h, const diagram::Function& function, const pt::FunctionDecl& decl) {
    const draw::Signature signature{.name = decl.name, .input = decl.input, .output = decl.output};
    const fluir::editor::Rect frame{0, 0, decl.location.width * h.unit(), decl.location.height * h.unit()};
    const auto expectPlaced = [&](const QGraphicsItem& part, fluir::ID id) {
      const fluir::editor::Rect rect = draw::paramOrReturnRect(signature, id, frame, h.ctx().layout);
      EXPECT_EQ(QPointF(rect.x, rect.y), part.pos()) << "part " << id;
    };

    const std::vector<pt::FunctionParameter> params =
      decl.input ? decl.input->parameters : std::vector<pt::FunctionParameter>{};
    EXPECT_EQ(params.size(), Interaction::directChildren<diagram::Parameter>(function).size());
    ASSERT_EQ(params.size(), function.parameters().size());
    for (std::size_t i = 0; i < params.size(); ++i) {
      const diagram::Parameter& item = *function.parameters()[i];
      ASSERT_EQ(params[i].id, item.id());
      expectPlaced(item, item.id());
      EXPECT_EQ(params[i].name, shownName(item));
      EXPECT_EQ(params[i].typeName, shownType(item));
    }

    const bool hasReturn = decl.output && decl.output->ret;
    EXPECT_EQ(hasReturn ? 1u : 0u, Interaction::directChildren<diagram::Return>(function).size());
    ASSERT_EQ(hasReturn, function.ret() != nullptr);
    if (hasReturn) {
      ASSERT_EQ(decl.output->ret->id, function.ret()->id());
      expectPlaced(*function.ret(), function.ret()->id());
      EXPECT_EQ(decl.output->ret->typeName, shownType(*function.ret()));
    }
  }

  void expectRouted(const diagram::Function& function) {
    for (const diagram::Conduit* conduit : Interaction::directChildren<diagram::Conduit>(*function.body())) {
      EXPECT_TRUE(testutil::routed(*conduit)) << "conduit " << conduit->id();
    }
  }

  /** Returns the conditional ID 2 in function ID 1 */
  pt::Conditional& conditionalOf(pt::ParseTree& tree) { return *elementAt<pt::Conditional>(tree, {1, 2}); }

  /** Returns the port item with the given inner id or null. */
  diagram::Port* portWith(const diagram::Conditional& conditional, fluir::ID innerId) {
    for (diagram::Port* port : conditional.wallPorts()) {
      if (port->innerId() == innerId) {
        return port;
      }
    }
    return nullptr;
  }

  void expectPorts(Interaction& h, const diagram::Conditional& conditional, const pt::Conditional& node) {
    const draw::Ports ports{.condition = node.condition, .inputs = node.inputs, .outputs = node.outputs};
    const fluir::editor::Rect frame{0, 0, node.location.width * h.unit(), node.location.height * h.unit()};
    const std::vector<draw::PortRef> refs = draw::portRefs(ports);

    EXPECT_EQ(refs.size(), Interaction::directChildren<diagram::Port>(conditional).size());
    ASSERT_EQ(refs.size(), conditional.wallPorts().size());
    for (std::size_t i = 0; i < refs.size(); ++i) {
      const diagram::Port& item = *conditional.wallPorts()[i];
      const fluir::ID innerId = draw::portOf(ports, refs[i])->innerId;
      const fluir::editor::Rect rect = draw::portRect(ports, refs[i], frame, h.ctx().layout);
      EXPECT_EQ(refs[i], item.ref()) << "port " << innerId;
      EXPECT_EQ(innerId, item.innerId());
      EXPECT_EQ(QPointF(rect.x, rect.y), item.pos()) << "port " << innerId;
      ASSERT_NE(nullptr, item.outer());
      ASSERT_NE(nullptr, item.inner());
      EXPECT_EQ(refs[i].output, item.outer()->isOutput()) << "port " << innerId;
      EXPECT_EQ(static_cast<int>(refs[i].index), item.outer()->index()) << "port " << innerId;
      EXPECT_NE(refs[i].output, item.inner()->isOutput()) << "port " << innerId;
    }
  }

  /** Checks every conduit around and inside the conditional with ID 2 is routed. */
  void expectRouted(Interaction& h, const diagram::Conditional& conditional) {
    for (const diagram::Scope* scope :
         {h.find<diagram::Function>(1).body(), conditional.thenBranch(), conditional.elseBranch()}) {
      for (const diagram::Conduit* conduit : Interaction::directChildren<diagram::Conduit>(*scope)) {
        EXPECT_TRUE(testutil::routed(*conduit)) << "conduit " << conduit->id();
      }
    }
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

TEST(TestSync, ShowsFunctionsNewName) {
  Interaction h("interaction/wired_function.fl");
  auto& function = h.find<diagram::Function>(1);
  pt::ParseTree tree = h.tree();
  declOf(tree).name = "renamed";

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&function, &h.find<diagram::Function>(1));
  EXPECT_EQ("renamed", nameFieldText(function));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, UpdatesParameter) {
  Interaction h("interaction/wired_function.fl");
  auto& function = h.find<diagram::Function>(1);
  diagram::Parameter* param = function.parameters().at(0);
  pt::ParseTree tree = h.tree();
  declOf(tree).input->parameters[0] = {.id = 2, .name = "renamed", .typeName = "I8"};

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&function, &h.find<diagram::Function>(1));
  ASSERT_EQ(std::vector{param}, function.parameters());
  expectParts(h, function, declOf(tree));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, AddsParameter) {
  Interaction h("interaction/wired_function.fl");
  auto& function = h.find<diagram::Function>(1);
  diagram::Parameter* kept = function.parameters().at(0);
  pt::ParseTree tree = h.tree();
  auto& params = declOf(tree).input->parameters;
  params.insert(params.begin(), {.id = 12, .name = "added", .typeName = "I32"});
  bodyOf(tree).conduits.at(6).input = 12;

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&function, &h.find<diagram::Function>(1));
  expectParts(h, function, declOf(tree));
  EXPECT_EQ(kept, function.parameters().at(1));
  EXPECT_EQ(&outputOf(*function.parameters().at(0)), h.find<diagram::Conduit>(6).source());
  expectRouted(function);
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, AddsParameterToFunctionWithoutInputBlock) {
  Interaction h("read/simple_binary_expr.fl");
  auto& function = h.find<diagram::Function>(1);
  pt::ParseTree tree = h.tree();
  ASSERT_FALSE(declOf(tree).input.has_value());
  declOf(tree).input = pt::FunctionInputBlock{.parameters = {{.id = 12, .name = "added", .typeName = "I32"}}};

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&function, &h.find<diagram::Function>(1));
  expectParts(h, function, declOf(tree));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, RemovesWiredParameter) {
  Interaction h("interaction/two_params.fl");
  auto& function = h.find<diagram::Function>(1);
  diagram::Parameter* kept = function.parameters().at(1);
  pt::ParseTree tree = h.tree();
  auto& params = declOf(tree).input->parameters;
  params.erase(params.begin());
  bodyOf(tree).conduits.erase(6);

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&function, &h.find<diagram::Function>(1));
  expectParts(h, function, declOf(tree));
  EXPECT_EQ(std::vector{kept}, function.parameters());
  EXPECT_EQ(0, count<diagram::Conduit>(h, 6));
  expectRouted(function);
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, RemovesInputBlockWithLastParam) {
  Interaction h("interaction/wired_function.fl");
  auto& function = h.find<diagram::Function>(1);
  pt::ParseTree tree = h.tree();
  declOf(tree).input.reset();
  bodyOf(tree).conduits.erase(6);

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&function, &h.find<diagram::Function>(1));
  expectParts(h, function, declOf(tree));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, ReordersParameters) {
  Interaction h("interaction/two_params.fl");
  auto& function = h.find<diagram::Function>(1);
  diagram::Parameter* first = function.parameters().at(0);
  diagram::Parameter* second = function.parameters().at(1);
  pt::ParseTree tree = h.tree();
  auto& params = declOf(tree).input->parameters;
  std::swap(params[0], params[1]);

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&function, &h.find<diagram::Function>(1));
  EXPECT_EQ((std::vector{second, first}), function.parameters());
  expectParts(h, function, declOf(tree));
  expectRouted(function);
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, AddsReturn) {
  Interaction h("read/simple_binary_expr.fl");
  auto& function = h.find<diagram::Function>(1);
  pt::ParseTree tree = h.tree();
  declOf(tree).output = pt::FunctionOutputBlock{.ret = pt::FunctionReturn{.id = 9, .typeName = "F64"}};
  bodyOf(tree).conduits.emplace(6,
                                pt::Conduit{.id = 6, .input = 1, .index = 0, .children = {{.target = 9, .index = 0}}});

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&function, &h.find<diagram::Function>(1));
  expectParts(h, function, declOf(tree));
  expectRouted(function);
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, RemovesWiredReturn) {
  Interaction h("interaction/wired_function.fl");
  auto& function = h.find<diagram::Function>(1);
  pt::ParseTree tree = h.tree();
  declOf(tree).output.reset();
  bodyOf(tree).conduits.erase(7);

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&function, &h.find<diagram::Function>(1));
  expectParts(h, function, declOf(tree));
  EXPECT_EQ(0, count<diagram::Conduit>(h, 7));
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, ReplacesReturnWithAnotherId) {
  Interaction h("interaction/wired_function.fl");
  auto& function = h.find<diagram::Function>(1);
  pt::ParseTree tree = h.tree();
  declOf(tree).output->ret = pt::FunctionReturn{.id = 12, .typeName = "I32"};
  bodyOf(tree).conduits.at(7).children = {{.target = 12, .index = 0}};

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&function, &h.find<diagram::Function>(1));
  expectParts(h, function, declOf(tree));
  ASSERT_NE(nullptr, function.ret());
  EXPECT_EQ(std::vector{&inputOf(*function.ret())}, h.find<diagram::Conduit>(7).sinks());
  expectRouted(function);
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, KeepsDraftInTheNameOfUnchangedSignature) {
  Interaction h("interaction/wired_function.fl");
  auto& function = h.find<diagram::Function>(1);
  pt::ParseTree tree = h.tree();
  elementAt<pt::Constant>(tree, {1, 5})->value = "2.0";
  h.typeInto(nameFieldOf(function), "draft");
  ASSERT_EQ("draft", nameFieldText(function));

  diagram::sync(tree, h.scene());

  EXPECT_EQ("draft", nameFieldText(function));
}

TEST(TestSync, MovesPort) {
  Interaction h("interaction/ported_conditional.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  const std::vector<diagram::Port*> before = conditional.wallPorts();
  pt::ParseTree tree = h.tree();
  conditionalOf(tree).inputs.at(0).y += 15;

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&conditional, &h.find<diagram::Conditional>(2));
  EXPECT_EQ(before, conditional.wallPorts());
  expectPorts(h, conditional, conditionalOf(tree));
  expectRouted(h, conditional);
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, AddsInputPort) {
  Interaction h("interaction/ported_conditional.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  const std::vector<diagram::Port*> before = conditional.wallPorts();
  pt::ParseTree tree = h.tree();
  conditionalOf(tree).inputs.push_back({.innerId = 12, .y = 40});

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&conditional, &h.find<diagram::Conditional>(2));
  expectPorts(h, conditional, conditionalOf(tree));
  for (diagram::Port* kept : before) {
    EXPECT_EQ(kept, portWith(conditional, kept->innerId()));
  }
  EXPECT_NE(nullptr, portWith(conditional, 12));
  expectRouted(h, conditional);
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, AddsOutputPort) {
  Interaction h("interaction/ported_conditional.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  const std::vector<diagram::Port*> before = conditional.wallPorts();
  pt::ParseTree tree = h.tree();
  conditionalOf(tree).outputs.push_back({.innerId = 12, .y = 40});

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&conditional, &h.find<diagram::Conditional>(2));
  expectPorts(h, conditional, conditionalOf(tree));
  for (diagram::Port* kept : before) {
    EXPECT_EQ(kept, portWith(conditional, kept->innerId()));
  }
  EXPECT_NE(nullptr, portWith(conditional, 12));
  expectRouted(h, conditional);
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, RemovesWiredInputPort) {
  Interaction h("interaction/ported_conditional.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  const diagram::Scope& body = *h.find<diagram::Function>(1).body();
  diagram::Port* kept = portWith(conditional, 3);
  ASSERT_NE(nullptr, getChild<diagram::Conduit>(*conditional.elseBranch(), 8));
  pt::ParseTree tree = h.tree();
  auto& node = conditionalOf(tree);
  node.inputs.erase(node.inputs.begin());
  node.elseScope->conduits.erase(8);
  bodyOf(tree).conduits.at(6).children = {{.target = 2, .index = 1}};

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&conditional, &h.find<diagram::Conditional>(2));
  expectPorts(h, conditional, conditionalOf(tree));
  EXPECT_EQ(nullptr, portWith(conditional, 2));
  ASSERT_EQ(kept, portWith(conditional, 3));
  EXPECT_EQ((draw::PortRef{.output = false, .index = 1}), kept->ref());
  EXPECT_EQ(nullptr, getChild<diagram::Conduit>(*conditional.elseBranch(), 8));
  const auto* conduit = getChild<diagram::Conduit>(body, 6);
  ASSERT_NE(nullptr, conduit);
  EXPECT_EQ(std::vector{kept->outer()}, conduit->sinks());
  expectRouted(h, conditional);
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, RemovesWiredOutputPort) {
  Interaction h("interaction/ported_conditional.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  const diagram::Scope& body = *h.find<diagram::Function>(1).body();
  pt::ParseTree tree = h.tree();
  auto& node = conditionalOf(tree);
  node.outputs.clear();
  node.thenScope->conduits.erase(7);
  node.elseScope->conduits.erase(8);
  bodyOf(tree).conduits.erase(7);

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&conditional, &h.find<diagram::Conditional>(2));
  expectPorts(h, conditional, conditionalOf(tree));
  EXPECT_EQ(nullptr, getChild<diagram::Conduit>(*conditional.thenBranch(), 7));
  EXPECT_EQ(nullptr, getChild<diagram::Conduit>(*conditional.elseBranch(), 8));
  EXPECT_EQ(nullptr, getChild<diagram::Conduit>(body, 7));
  expectRouted(h, conditional);
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, ReordersPorts) {
  Interaction h("interaction/ported_conditional.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  diagram::Port* first = portWith(conditional, 2);
  diagram::Port* second = portWith(conditional, 3);
  pt::ParseTree tree = h.tree();
  auto& inputs = conditionalOf(tree).inputs;
  std::swap(inputs.at(0), inputs.at(1));
  bodyOf(tree).conduits.at(6).children = {{.target = 2, .index = 1}};

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&conditional, &h.find<diagram::Conditional>(2));
  expectPorts(h, conditional, conditionalOf(tree));
  EXPECT_EQ(first, portWith(conditional, 2));
  EXPECT_EQ(second, portWith(conditional, 3));
  EXPECT_EQ((draw::PortRef{.output = false, .index = 2}), first->ref());
  EXPECT_EQ((draw::PortRef{.output = false, .index = 1}), second->ref());
  expectRouted(h, conditional);
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, ReplacesPortWithAnotherId) {
  Interaction h("interaction/ported_conditional.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  const diagram::Scope& body = *h.find<diagram::Function>(1).body();
  pt::ParseTree tree = h.tree();
  auto& node = conditionalOf(tree);
  node.inputs.at(1).innerId = 12;
  node.thenScope->conduits.at(6).input = 12;

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&conditional, &h.find<diagram::Conditional>(2));
  expectPorts(h, conditional, conditionalOf(tree));
  EXPECT_EQ(nullptr, portWith(conditional, 3));
  const diagram::Port* rebuilt = portWith(conditional, 12);
  ASSERT_NE(nullptr, rebuilt);
  const auto* outer = getChild<diagram::Conduit>(body, 6);
  ASSERT_NE(nullptr, outer);
  EXPECT_EQ(std::vector{rebuilt->outer()}, outer->sinks());
  const auto* inner = getChild<diagram::Conduit>(*conditional.thenBranch(), 6);
  ASSERT_NE(nullptr, inner);
  EXPECT_EQ(rebuilt->inner(), inner->source());
  expectRouted(h, conditional);
  EXPECT_EQ(tree, h.tree());
}

TEST(TestSync, ShownBranchSurvivesEditToConditional) {
  Interaction h("read/conditional_with_body.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  conditional.switchBranch();
  pt::ParseTree tree = h.tree();
  conditionalOf(tree).location.x += 7;

  diagram::sync(tree, h.scene());

  EXPECT_EQ(&conditional, &h.find<diagram::Conditional>(2));
  EXPECT_TRUE(conditional.elseBranch()->isVisible());
  EXPECT_FALSE(conditional.thenBranch()->isVisible());
}

TEST(TestSync, ShownBranchSurvivesEditToChildNode) {
  Interaction h("read/conditional_with_body.fl");
  auto& conditional = h.find<diagram::Conditional>(2);
  conditional.switchBranch();
  pt::ParseTree tree = h.tree();
  auto* next = elementAt<pt::Constant>(tree, {1, 2, fluir::editor::ELSE_BRANCH_ID, 2});
  ASSERT_NE(nullptr, next);
  next->value = "9.5";

  diagram::sync(tree, h.scene());

  EXPECT_TRUE(conditional.elseBranch()->isVisible());
  EXPECT_FALSE(conditional.thenBranch()->isVisible());
}

TEST(TestSync, RecreatedConditionalShowsThen) {
  Interaction h("read/conditional_with_body.fl");
  h.find<diagram::Conditional>(2).switchBranch();

  h.doc().push(std::make_unique<fluir::editor::DeleteElement>(fluir::FullID{1, 2}));
  flushQueued();
  ASSERT_EQ(0, count<diagram::Conditional>(h, 2));
  h.doc().undo();
  flushQueued();

  ASSERT_EQ(1, count<diagram::Conditional>(h, 2));
  const auto& recreated = h.find<diagram::Conditional>(2);
  EXPECT_TRUE(recreated.thenBranch()->isVisible());
  EXPECT_FALSE(recreated.elseBranch()->isVisible());
}
