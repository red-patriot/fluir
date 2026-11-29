#include <variant>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/commands/add_parameter.hpp"
#include "editor/commands/add_return.hpp"
#include "editor/commands/delete_parameter.hpp"
#include "editor/commands/delete_return.hpp"
#include "editor/diagram/conduit.hpp"
#include "editor/diagram/function.hpp"
#include "editor/diagram/parameter.hpp"
#include "editor/diagram/return.hpp"
#include "editor/diagram/shape/line_edit.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace pt = fluir::pt;
namespace shape = fluir::editor::diagram::shape;
using fluir::editor::AddParameter;
using fluir::editor::AddReturn;
using fluir::editor::DeleteParameter;
using fluir::editor::DeleteReturn;
using testutil::flushQueued;
using testutil::Interaction;

namespace {
  pt::FunctionDecl& fnOf(pt::ParseTree& tree) { return std::get<pt::FunctionDecl>(tree.declarations.at(1)); }

  /** The name field of the parameter at the given row. */
  shape::LineEdit& nameAt(Interaction& h, std::size_t row) {
    const fluir::ID id = h.find<diagram::Function>(1).signature().input->parameters.at(row).id;
    return *Interaction::directChildren<shape::LineEdit>(h.find<diagram::Parameter>(id)).at(0);
  }

}  // namespace

TEST(AddParameter, AppendsAnI32ParameterAfterTheLastAndUndoRemovesIt) {
  Interaction h("interaction/wired_function.fl");
  auto& function = h.find<diagram::Function>(1);
  const pt::ParseTree before = h.tree();
  pt::ParseTree expected = before;
  fnOf(expected).input->parameters.push_back({.id = 10, .name = "param2", .typeName = "I32"});

  h.stack().push(new AddParameter(function));

  EXPECT_EQ(h.tree(), expected);
  EXPECT_EQ(nameAt(h, 1).toPlainText(), "param2");
  EXPECT_NO_THROW(Interaction::terminalOf(h.find<diagram::Parameter>(10), true, 0));
  h.stack().undo();
  EXPECT_EQ(h.tree(), before);
  EXPECT_EQ(testutil::all<diagram::Parameter>(h.scene()).size(), 1U);
  h.stack().redo();
  EXPECT_EQ(h.tree(), expected);
}

TEST(AddParameter, AddsAnInputBlockToAFunctionWithoutOne) {
  Interaction h("read/single_empty_function.fl");
  const pt::ParseTree before = h.tree();
  pt::ParseTree expected = before;
  fnOf(expected).input = pt::FunctionInputBlock{.parameters = {{.id = 1, .name = "param1", .typeName = "I32"}}};

  h.stack().push(new AddParameter(h.find<diagram::Function>(1)));

  EXPECT_EQ(h.tree(), expected);
  h.stack().undo();
  EXPECT_EQ(h.tree(), before);
}

TEST(AddReturn, AddsAnI32ReturnAndUndoRemovesIt) {
  Interaction h("read/single_empty_function.fl");
  const pt::ParseTree before = h.tree();
  pt::ParseTree expected = before;
  fnOf(expected).output = pt::FunctionOutputBlock{.ret = pt::FunctionReturn{.id = 1, .typeName = "I32"}};

  h.stack().push(new AddReturn(h.find<diagram::Function>(1)));

  EXPECT_EQ(h.tree(), expected);
  EXPECT_NO_THROW(Interaction::terminalOf(h.find<diagram::Return>(1), false, 0));
  h.stack().undo();
  EXPECT_EQ(h.tree(), before);
  EXPECT_TRUE(testutil::all<diagram::Return>(h.scene()).empty());
  h.stack().redo();
  EXPECT_EQ(h.tree(), expected);
}

TEST(DeleteParameter, DropsItsConduitsAndTheLastLeavesAnEmptyInputBlock) {
  Interaction h("interaction/wired_function.fl");
  const pt::ParseTree before = h.tree();
  pt::ParseTree expected = before;
  fnOf(expected).input->parameters.clear();
  fnOf(expected).body.conduits.erase(6);

  h.stack().push(new DeleteParameter(h.find<diagram::Function>(1), 2));

  EXPECT_EQ(h.tree(), expected);
  EXPECT_TRUE(testutil::all<diagram::Parameter>(h.scene()).empty());
  h.stack().undo();
  EXPECT_EQ(h.tree(), before);
  EXPECT_TRUE(testutil::routed(h.find<diagram::Conduit>(6)));
  h.stack().redo();
  EXPECT_EQ(h.tree(), expected);
}

TEST(DeleteReturn, DropsTheConduitsLandingOnIt) {
  Interaction h("interaction/wired_function.fl");
  const pt::ParseTree before = h.tree();
  pt::ParseTree expected = before;
  fnOf(expected).output->ret.reset();
  fnOf(expected).body.conduits.erase(7);

  h.stack().push(new DeleteReturn(h.find<diagram::Function>(1)));

  EXPECT_EQ(h.tree(), expected);
  h.stack().undo();
  EXPECT_EQ(h.tree(), before);
  EXPECT_TRUE(testutil::routed(h.find<diagram::Conduit>(7)));
}

TEST(DeleteParameter, LaterParametersMoveUpAndTheirFieldsFollow) {
  Interaction h("read/function_with_input_only.fl");
  auto& function = h.find<diagram::Function>(1);

  h.stack().push(new DeleteParameter(function, 2));

  EXPECT_EQ(nameAt(h, 0).toPlainText(), "b");
  h.stack().undo();
  EXPECT_EQ(nameAt(h, 0).toPlainText(), "a");
  EXPECT_EQ(nameAt(h, 1).toPlainText(), "b");
}

TEST(DeleteParameter, EditingAParameterThatMovedUpEditsIt) {
  Interaction h("read/function_with_input_only.fl");
  auto& function = h.find<diagram::Function>(1);
  h.stack().push(new DeleteParameter(function, 2));

  h.typeInto(nameAt(h, 0), "c");
  h.key(Qt::Key_Return);
  flushQueued();

  pt::ParseTree tree = h.tree();
  ASSERT_EQ(fnOf(tree).input->parameters.size(), 1U);
  EXPECT_EQ(fnOf(tree).input->parameters.front().name, "c");
}
