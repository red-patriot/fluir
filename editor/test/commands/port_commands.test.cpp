#include <stdexcept>
#include <variant>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/commands/add_port.hpp"
#include "editor/commands/delete_port.hpp"
#include "editor/commands/move_port.hpp"
#include "interaction.hpp"

namespace pt = fluir::pt;
using fluir::editor::AddPort;
using fluir::editor::DeletePort;
using fluir::editor::MovePort;

namespace {
  const fluir::FullID CONDITIONAL{1, 2};
  // A missing function, a missing node, a node that is not a conditional, and a function.
  const std::vector<fluir::FullID> NOT_CONDITIONALS{{99, 2}, {1, 99}, {1, 4}, {1}};

  constexpr fluir::ID CONDITION = 1;
  constexpr fluir::ID FIRST_INPUT = 2;
  constexpr fluir::ID SECOND_INPUT = 3;
  constexpr fluir::ID OUTPUT = 4;

  const pt::BlockPort NEW_PORT{.innerId = 20, .y = 40};

  pt::Block& bodyOf(pt::ParseTree& tree) { return std::get<pt::FunctionDecl>(tree.declarations.at(1)).body; }

  pt::Conditional& conditionalOf(pt::ParseTree& tree) { return std::get<pt::Conditional>(bodyOf(tree).nodes.at(2)); }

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

class TestPortCommands : public ::testing::Test {
 public:
  const pt::ParseTree original = testutil::loadTree("interaction/ported_conditional.fl");
  pt::ParseTree expected = original;
};

TEST_F(TestPortCommands, AddPortAppendsAnInput) {
  conditionalOf(expected).inputs.push_back(NEW_PORT);
  AddPort uut(CONDITIONAL, false, NEW_PORT);

  expectRoundTrip(uut, original, expected);
}

TEST_F(TestPortCommands, AddPortAppendsOutput) {
  conditionalOf(expected).outputs.push_back(NEW_PORT);
  AddPort uut(CONDITIONAL, true, NEW_PORT);

  expectRoundTrip(uut, original, expected);
}

TEST_F(TestPortCommands, AddPortThrowsOnExistingInnerId) {
  for (const fluir::ID held : {CONDITION, SECOND_INPUT, OUTPUT}) {
    for (const bool output : {false, true}) {
      AddPort uut(CONDITIONAL, output, {.innerId = held, .y = 40});
      pt::ParseTree tree = original;

      EXPECT_THROW(uut.execute(tree), std::logic_error) << held;
      EXPECT_EQ(tree, original) << held;
    }
  }
}

TEST_F(TestPortCommands, AddPortIgnoresWhatIsNotConditional) {
  for (const fluir::FullID& id : NOT_CONDITIONALS) {
    AddPort uut(id, false, NEW_PORT);

    expectNoOp(uut, original);
  }
}

TEST_F(TestPortCommands, DeletingAnInputDropsItsInnerWiresAndShiftsLaterOuterWiresDown) {
  auto& inputs = conditionalOf(expected).inputs;
  inputs.erase(inputs.begin());
  conditionalOf(expected).elseScope->conduits.erase(8);
  bodyOf(expected).conduits.at(6).children.front().index = 1;
  DeletePort uut(CONDITIONAL, FIRST_INPUT);

  expectRoundTrip(uut, original, expected);
}

TEST_F(TestPortCommands, DeletingWiredInputDropsWiresOnBothSides) {
  conditionalOf(expected).inputs.pop_back();
  conditionalOf(expected).thenScope->conduits.erase(6);
  bodyOf(expected).conduits.erase(6);
  DeletePort uut(CONDITIONAL, SECOND_INPUT);

  expectRoundTrip(uut, original, expected);
}

TEST_F(TestPortCommands, DeletingInputKeepsTheOtherSinks) {
  pt::ParseTree fanned = original;
  bodyOf(fanned).conduits.at(6).children = {
    {.target = 2, .index = 1}, {.target = 2, .index = 2}, {.target = 4, .index = 0}};
  expected = fanned;
  auto& inputs = conditionalOf(expected).inputs;
  inputs.erase(inputs.begin());
  conditionalOf(expected).elseScope->conduits.erase(8);
  bodyOf(expected).conduits.at(6).children = {{.target = 2, .index = 1}, {.target = 4, .index = 0}};
  DeletePort uut(CONDITIONAL, FIRST_INPUT);

  expectRoundTrip(uut, fanned, expected);
}

TEST_F(TestPortCommands, DeletingOutputDropsWiresOutsideAndInBranches) {
  conditionalOf(expected).outputs.clear();
  conditionalOf(expected).thenScope->conduits.erase(7);
  conditionalOf(expected).elseScope->conduits.erase(8);
  bodyOf(expected).conduits.erase(7);
  DeletePort uut(CONDITIONAL, OUTPUT);

  expectRoundTrip(uut, original, expected);
}

TEST_F(TestPortCommands, DeletingOutputShiftsLaterOuterWiresDown) {
  pt::ParseTree two = original;
  conditionalOf(two).outputs.push_back(NEW_PORT);
  bodyOf(two).conduits.emplace(8,
                               pt::Conduit{.id = 8, .input = 2, .index = 1, .children = {{.target = 4, .index = 0}}});
  expected = two;
  auto& outputs = conditionalOf(expected).outputs;
  outputs.erase(outputs.begin());
  conditionalOf(expected).thenScope->conduits.erase(7);
  conditionalOf(expected).elseScope->conduits.erase(8);
  bodyOf(expected).conduits.erase(7);
  bodyOf(expected).conduits.at(8).index = 0;
  DeletePort uut(CONDITIONAL, OUTPUT);

  expectRoundTrip(uut, two, expected);
}

TEST_F(TestPortCommands, DeletePortIgnoresCondition) {
  DeletePort uut(CONDITIONAL, CONDITION);

  expectNoOp(uut, original);
}

TEST_F(TestPortCommands, DeletePortIgnoresMissing) {
  DeletePort missingPort(CONDITIONAL, 99);
  expectNoOp(missingPort, original);

  for (const fluir::FullID& id : NOT_CONDITIONALS) {
    DeletePort uut(id, FIRST_INPUT);

    expectNoOp(uut, original);
  }
}

TEST_F(TestPortCommands, MovePortSetsY) {
  conditionalOf(expected).condition.y = 41;
  MovePort condition(CONDITIONAL, CONDITION, 41);
  expectRoundTrip(condition, original, expected);

  expected = original;
  conditionalOf(expected).inputs.back().y = 42;
  MovePort input(CONDITIONAL, SECOND_INPUT, 42);
  expectRoundTrip(input, original, expected);

  expected = original;
  conditionalOf(expected).outputs.front().y = 43;
  MovePort output(CONDITIONAL, OUTPUT, 43);
  expectRoundTrip(output, original, expected);
}

TEST_F(TestPortCommands, MovePortIgnoresMissing) {
  MovePort missingPort(CONDITIONAL, 99, 41);
  expectNoOp(missingPort, original);

  for (const fluir::FullID& id : NOT_CONDITIONALS) {
    MovePort uut(id, FIRST_INPUT, 41);

    expectNoOp(uut, original);
  }
}
