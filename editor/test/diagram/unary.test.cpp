#include "editor/diagram/unary.hpp"

#include <filesystem>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/operator.hpp"
#include "editor/diagram/shape/choice.hpp"
#include "editor/document/tree_path.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace shape = fluir::editor::diagram::shape;
namespace pt = fluir::pt;
using fluir::editor::elementAt;
using testutil::flushQueued;
using testutil::Interaction;

class TestUnary : public testing::Test {
 protected:
  diagram::Unary& unary() { return h.find<diagram::Unary>(5); }
  shape::Choice& choice() { return *Interaction::directChildren<shape::Choice>(unary()).at(0); }

  Interaction h{"interaction/leaf_edits.fl"};
};

TEST_F(TestUnary, PicksOperator) {
  h.choose(choice(), "!");

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_EQ(elementAt<pt::Unary>(h.doc().tree(), {1, 5})->op, fluir::Operator::BANG);
  EXPECT_EQ(unary().data().op, fluir::Operator::MINUS) << "the item waits for the queued sync";
  flushQueued();
  EXPECT_EQ(unary().data().op, fluir::Operator::BANG);
  EXPECT_EQ(choice().text(), "!");
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&unary()});
}

class TestUnaryOnEachFixture : public testing::TestWithParam<std::filesystem::path> { };

TEST_P(TestUnaryOnEachFixture, ShowsItsData) {
  Interaction h(GetParam().string());

  for (const auto* unary : testutil::all<diagram::Unary>(h.scene())) {
    const auto choices = Interaction::directChildren<shape::Choice>(*unary);
    ASSERT_EQ(choices.size(), 1U) << unary->id();
    EXPECT_EQ(choices[0]->text().toStdString(), fluir::stringify(unary->data().op)) << unary->id();
  }
}

INSTANTIATE_TEST_SUITE_P(Fixtures,
                         TestUnaryOnEachFixture,
                         testing::ValuesIn(testutil::readWriteFixtures(true)),
                         testutil::fixtureName);
