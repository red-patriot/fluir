#include <utility>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "document/programs.hpp"
#include "editor/commands/rename.hpp"
#include "editor/commands/set_param_name.hpp"
#include "editor/commands/set_param_type.hpp"
#include "editor/commands/set_return_type.hpp"
#include "editor/document/doc_command.hpp"
#include "editor/document/tree_path.hpp"

namespace pt = fluir::pt;
using fluir::editor::DocCommand;
using fluir::editor::elementAt;
using fluir::editor::Rename;
using fluir::editor::SetParamName;
using fluir::editor::SetParamType;
using fluir::editor::SetReturnType;

namespace {
  /** Returns basicProgram plus function 40 with parameters 1 and 2 and return 3. */
  pt::ParseTree programWithSignature() {
    pt::ParseTree tree = fluir::editor::test::basicProgram();
    pt::FunctionDecl add = fluir::editor::test::functionNode(40, "add");
    add.input = pt::FunctionInputBlock{
      .parameters = {{.id = 1, .name = "a", .typeName = "I32"}, {.id = 2, .name = "b", .typeName = "F64"}}};
    add.output = pt::FunctionOutputBlock{.ret = pt::FunctionReturn{.id = 3, .typeName = "I32"}};
    tree.declarations.emplace(40, std::move(add));
    return tree;
  }

  pt::FunctionDecl& addOf(pt::ParseTree& tree) { return *elementAt<pt::FunctionDecl>(tree, {40}); }
}  // namespace

class TestSignatureFieldCommands : public ::testing::Test {
 public:
  const pt::ParseTree original = programWithSignature();
  pt::ParseTree expected = original;
  pt::ParseTree tree = original;

  // Executes, undoes, and redoes `uut`.
  void expectRoundTrip(DocCommand& uut) {
    uut.execute(tree);
    EXPECT_EQ(tree, expected);

    uut.undo(tree);
    EXPECT_EQ(tree, original);

    uut.execute(tree);
    EXPECT_EQ(tree, expected);
  }

  void expectNoOp(DocCommand&& uut) {
    uut.execute(tree);
    EXPECT_EQ(tree, original);

    uut.undo(tree);
    EXPECT_EQ(tree, original);
  }
};

TEST_F(TestSignatureFieldCommands, RenamesFunction) {
  addOf(expected).name = "sum";
  Rename uut(40, "sum");

  expectRoundTrip(uut);
}

TEST_F(TestSignatureFieldCommands, RenameIgnoresWhatIsNotAFunction) {
  expectNoOp(Rename(99, "sum"));
  expectNoOp(Rename(10, "sum"));
}

TEST_F(TestSignatureFieldCommands, SetsParameterName) {
  addOf(expected).input->parameters[1].name = "rhs";
  SetParamName uut(40, 2, "rhs");

  expectRoundTrip(uut);
}

TEST_F(TestSignatureFieldCommands, SetParamNameFollowsIdThroughReorder) {
  SetParamName uut(40, 2, "rhs");
  std::swap(addOf(tree).input->parameters[0], addOf(tree).input->parameters[1]);
  expected = tree;
  addOf(expected).input->parameters[0].name = "rhs";

  uut.execute(tree);

  EXPECT_EQ(tree, expected);
}

TEST_F(TestSignatureFieldCommands, SetParamNameIgnoresMissingParameter) {
  expectNoOp(SetParamName(99, 1, "x"));
  expectNoOp(SetParamName(10, 1, "x"));
  expectNoOp(SetParamName(40, 99, "x"));
  expectNoOp(SetParamName(1, 1, "x"));
}

TEST_F(TestSignatureFieldCommands, SetsParameterType) {
  addOf(expected).input->parameters[1].typeName = "U8";
  SetParamType uut(40, 2, "U8");

  expectRoundTrip(uut);
}

TEST_F(TestSignatureFieldCommands, SetParamTypeIgnoresMissingParameter) {
  expectNoOp(SetParamType(99, 1, "U8"));
  expectNoOp(SetParamType(10, 1, "U8"));
  expectNoOp(SetParamType(40, 99, "U8"));
  expectNoOp(SetParamType(1, 1, "U8"));
}

TEST_F(TestSignatureFieldCommands, SetsReturnType) {
  addOf(expected).output->ret->typeName = "BOOL";
  SetReturnType uut(40, "BOOL");

  expectRoundTrip(uut);
}

TEST_F(TestSignatureFieldCommands, SetReturnTypeIgnoresMissingReturn) {
  expectNoOp(SetReturnType(99, "BOOL"));
  expectNoOp(SetReturnType(10, "BOOL"));
  expectNoOp(SetReturnType(1, "BOOL"));
}
