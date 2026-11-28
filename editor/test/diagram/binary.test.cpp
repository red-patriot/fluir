#include "editor/diagram/binary.hpp"

#include <filesystem>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/operator.hpp"
#include "editor/diagram/shape/choice.hpp"
#include "editor/document/tree_path.hpp"
#include "editor/scene/item_style.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace shape = fluir::editor::diagram::shape;
namespace pt = fluir::pt;
using fluir::editor::elementAt;
using testutil::flushQueued;
using testutil::Interaction;

class TestBinary : public testing::Test {
 protected:
  diagram::Binary& binary() { return h.find<diagram::Binary>(4); }
  shape::Choice& choice() { return *Interaction::directChildren<shape::Choice>(binary()).at(0); }

  Interaction h{"interaction/leaf_edits.fl"};
};

TEST_F(TestBinary, PicksAnOperator) {
  h.choose(choice(), "*");

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_EQ(elementAt<pt::Binary>(h.doc().tree(), {1, 4})->op, fluir::Operator::STAR);
  EXPECT_EQ(binary().data().op, fluir::Operator::PLUS) << "the item waits for the queued sync";
  flushQueued();
  EXPECT_EQ(binary().data().op, fluir::Operator::STAR);
  EXPECT_EQ(choice().text(), "*");
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&binary()});
}

TEST_F(TestBinary, UndoRestoresOldOperator) {
  const pt::ParseTree before = h.doc().tree();
  h.choose(choice(), "*");
  flushQueued();

  h.stack().undo();
  flushQueued();

  EXPECT_EQ(h.doc().tree(), before);
  EXPECT_EQ(choice().text(), "+");
}

// TODO DM
TEST_F(TestBinary, ShowsTheOperatorInTheUiFont) { EXPECT_EQ(choice().font(), fluir::editor::style::uiFont()); }

class TestBinaryOnEachFixture : public testing::TestWithParam<std::filesystem::path> { };

TEST_P(TestBinaryOnEachFixture, ShowsItsData) {
  Interaction h(GetParam().string());

  for (const auto* binary : testutil::all<diagram::Binary>(h.scene())) {
    const auto choices = Interaction::directChildren<shape::Choice>(*binary);
    ASSERT_EQ(choices.size(), 1U) << binary->id();
    EXPECT_EQ(choices[0]->text().toStdString(), fluir::stringify(binary->data().op)) << binary->id();
  }
}

INSTANTIATE_TEST_SUITE_P(Test,
                         TestBinaryOnEachFixture,
                         testing::ValuesIn(testutil::readWriteFixtures(true)),
                         testutil::fixtureName);
