#include <stdexcept>
#include <utility>
#include <variant>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "document/programs.hpp"
#include "editor/commands/add_parameter.hpp"
#include "editor/commands/add_return.hpp"
#include "editor/commands/delete_parameter.hpp"
#include "editor/commands/delete_return.hpp"

namespace pt = fluir::pt;
using fluir::editor::AddParameter;
using fluir::editor::AddReturn;
using fluir::editor::DeleteParameter;
using fluir::editor::DeleteReturn;

namespace {
  pt::FunctionDecl& fnOf(pt::ParseTree& tree, fluir::ID id = 40) {
    return std::get<pt::FunctionDecl>(tree.declarations.at(id));
  }

  /** Returns basicProgram plus function with several params and return wired. */
  pt::ParseTree signatureProgram() {
    pt::ParseTree tree = fluir::editor::test::basicProgram();
    pt::FunctionDecl fn = fluir::editor::test::functionNode(40, "signed");
    fn.input = pt::FunctionInputBlock{
      .parameters = {{.id = 1, .name = "x", .typeName = "F64"}, {.id = 2, .name = "y", .typeName = "I32"}}};
    fn.output = pt::FunctionOutputBlock{.ret = pt::FunctionReturn{.id = 3, .typeName = "F64"}};
    fn.body.nodes.emplace(4, pt::Binary{.id = 4, .location = {}, .op = fluir::Operator::PLUS});
    fn.body.nodes.emplace(5, pt::Unary{.id = 5, .location = {}, .op = fluir::Operator::MINUS});
    fn.body.conduits.emplace(6, pt::Conduit{.id = 6, .input = 1, .index = 0, .children = {{.target = 4, .index = 0}}});
    fn.body.conduits.emplace(7, pt::Conduit{.id = 7, .input = 2, .index = 0, .children = {{.target = 4, .index = 1}}});
    fn.body.conduits.emplace(
      8,
      pt::Conduit{.id = 8, .input = 4, .index = 0, .children = {{.target = 3, .index = 0}, {.target = 5, .index = 0}}});
    tree.declarations.emplace(40, std::move(fn));
    return tree;
  }

  const pt::FunctionParameter NEW_PARAM{.id = 9, .name = "z", .typeName = "U8"};
  const pt::FunctionReturn NEW_RETURN{.id = 9, .typeName = "U8"};

  /** Executes, undoes and redoes `uut` from `original`, expecting `expected` after each execute. */
  void expectRoundTrip(fluir::editor::DocCommand& uut, const pt::ParseTree& original, const pt::ParseTree& expected) {
    pt::ParseTree tree = original;

    uut.execute(tree);
    EXPECT_EQ(tree, expected) << "execute";

    uut.undo(tree);
    EXPECT_EQ(tree, original) << "undo";

    uut.execute(tree);
    EXPECT_EQ(tree, expected) << "redo";
  }

  void expectNoOp(fluir::editor::DocCommand& uut, const pt::ParseTree& original) {
    expectRoundTrip(uut, original, original);
  }
}  // namespace

class TestSignatureCommands : public ::testing::Test {
 public:
  const pt::ParseTree original = signatureProgram();
  pt::ParseTree expected = original;
};

TEST_F(TestSignatureCommands, AddParameterAppends) {
  fnOf(expected).input->parameters.push_back(NEW_PARAM);
  AddParameter uut(40, NEW_PARAM);

  expectRoundTrip(uut, original, expected);
}

TEST_F(TestSignatureCommands, CanAddParamWithNoInputBlock) {
  pt::ParseTree undone = original;
  fnOf(undone, 1).input = pt::FunctionInputBlock{};
  fnOf(expected, 1).input = pt::FunctionInputBlock{.parameters = {NEW_PARAM}};
  AddParameter uut(1, NEW_PARAM);
  pt::ParseTree tree = original;

  uut.execute(tree);
  EXPECT_EQ(tree, expected);
  uut.undo(tree);
  EXPECT_EQ(tree, undone);
  uut.execute(tree);
  EXPECT_EQ(tree, expected);
}

TEST_F(TestSignatureCommands, AddParameterThrowsOnAHeldParameterId) {
  AddParameter uut(40, {.id = 2, .name = "z", .typeName = "U8"});
  pt::ParseTree tree = original;

  EXPECT_THROW(uut.execute(tree), std::logic_error);
  EXPECT_EQ(tree, original);
}

TEST_F(TestSignatureCommands, AddParameterIgnoresWhatIsNotAFunction) {
  for (const fluir::ID id : {fluir::ID{99}, fluir::ID{10}}) {
    AddParameter uut(id, NEW_PARAM);

    expectNoOp(uut, original);
  }
}

TEST_F(TestSignatureCommands, CanAddReturnWithNoOutputBlock) {
  pt::ParseTree undone = original;
  fnOf(undone, 1).output = pt::FunctionOutputBlock{};
  fnOf(expected, 1).output = pt::FunctionOutputBlock{.ret = NEW_RETURN};
  AddReturn uut(1, NEW_RETURN);
  pt::ParseTree tree = original;

  uut.execute(tree);
  EXPECT_EQ(tree, expected);
  uut.undo(tree);
  EXPECT_EQ(tree, undone);
  uut.execute(tree);
  EXPECT_EQ(tree, expected);
}

TEST_F(TestSignatureCommands, AddReturnThrowsWhenAReturnExists) {
  AddReturn uut(40, NEW_RETURN);
  pt::ParseTree tree = original;

  EXPECT_THROW(uut.execute(tree), std::logic_error);
  EXPECT_EQ(tree, original);
}

TEST_F(TestSignatureCommands, AddReturnIgnoresWhatIsNotAFunction) {
  for (const fluir::ID id : {fluir::ID{99}, fluir::ID{10}}) {
    AddReturn uut(id, NEW_RETURN);

    expectNoOp(uut, original);
  }
}

TEST_F(TestSignatureCommands, DeleteParameterDropsTheConduitsFromIt) {
  auto& params = fnOf(expected).input->parameters;
  params.erase(params.begin());
  fnOf(expected).body.conduits.erase(6);
  DeleteParameter uut(40, 1);

  expectRoundTrip(uut, original, expected);
}

TEST_F(TestSignatureCommands, UndoingDeleteParameterRestoresItsPosition) {
  fnOf(expected).input->parameters.pop_back();
  fnOf(expected).body.conduits.erase(7);
  DeleteParameter uut(40, 2);

  expectRoundTrip(uut, original, expected);
}

TEST_F(TestSignatureCommands, DeletingTheLastParameterLeavesAnEmptyInputBlock) {
  pt::ParseTree single = original;
  fnOf(single).input->parameters.pop_back();
  fnOf(single).body.conduits.erase(7);
  expected = single;
  fnOf(expected).input->parameters.clear();
  fnOf(expected).body.conduits.erase(6);
  DeleteParameter uut(40, 1);

  expectRoundTrip(uut, single, expected);
}

TEST_F(TestSignatureCommands, DeleteParameterIgnoresWhatIsMissing) {
  for (const auto& [fnId, paramId] : {std::pair<fluir::ID, fluir::ID>{99, 1}, {10, 1}, {1, 1}, {40, 99}}) {
    DeleteParameter uut(fnId, paramId);

    expectNoOp(uut, original);
  }
}

TEST_F(TestSignatureCommands, DeleteReturnCutsTheOutputsToIt) {
  fnOf(expected).output->ret.reset();
  fnOf(expected).body.conduits.at(8).children = {{.target = 5, .index = 0}};
  DeleteReturn uut(40);

  expectRoundTrip(uut, original, expected);
}

TEST_F(TestSignatureCommands, DeleteReturnDropsAConduitLeftEmpty) {
  pt::ParseTree single = original;
  fnOf(single).body.conduits.at(8).children = {{.target = 3, .index = 0}};
  expected = single;
  fnOf(expected).output->ret.reset();
  fnOf(expected).body.conduits.erase(8);
  DeleteReturn uut(40);

  expectRoundTrip(uut, single, expected);
}

TEST_F(TestSignatureCommands, DeleteReturnIgnoresWhatIsMissing) {
  pt::ParseTree empty = original;
  fnOf(empty, 1).output = pt::FunctionOutputBlock{};

  for (const fluir::ID id : {fluir::ID{99}, fluir::ID{10}, fluir::ID{1}, fluir::ID{2}}) {
    DeleteReturn uut(id);

    expectNoOp(uut, empty);
  }
}
