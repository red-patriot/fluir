#include "editor/diagram/constant.hpp"

#include <filesystem>
#include <QString>
#include <QTextCursor>
#include <string>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/core/literal_text.hpp"
#include "editor/core/scope_path.hpp"
#include "editor/diagram/function.hpp"
#include "editor/diagram/shape/line_edit.hpp"
#include "editor/diagram/shape/text_edit.hpp"
#include "editor/diagram/shape/toggle.hpp"
#include "editor/document/tree_path.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace shape = fluir::editor::diagram::shape;
namespace pt = fluir::pt;
using fluir::editor::elementAt;
using testutil::flushQueued;
using testutil::Interaction;

class TestConstant : public testing::Test {
 protected:
  diagram::Constant& constant(fluir::ID id) { return h.find<diagram::Constant>(id); }
  shape::LineEdit& field(fluir::ID id) { return *Interaction::directChildren<shape::LineEdit>(constant(id)).at(0); }
  shape::Toggle& toggle() { return *Interaction::directChildren<shape::Toggle>(constant(3)).at(0); }
  std::string stored(const fluir::FullID& path) { return elementAt<pt::Constant>(h.doc().tree(), path)->value; }
  void enter(const QGraphicsItem& field, const QString& text) {
    h.typeInto(field, text);
    h.key(Qt::Key_Return);
  }
  void clickAway() { h.click(h.aimAt(h.find<diagram::Function>(1).sceneBoundingRect().topLeft() - QPointF(20, 20))); }

  Interaction h{"interaction/leaf_edits.fl"};
};

TEST_F(TestConstant, CommitsIntLiteral) {
  enter(field(1), "42");

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_EQ(stored({1, 1}), "42");
  EXPECT_EQ(constant(1).data().value, "-5") << "the item waits for the queued sync";
  flushQueued();
  EXPECT_EQ(constant(1).data().value, "42");
  EXPECT_EQ(field(1).toPlainText(), "42");
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&constant(1)});
}

TEST_F(TestConstant, TogglesBool) {
  h.click(h.aim(toggle()));

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_EQ(stored({1, 3}), "true");
  EXPECT_EQ(constant(3).data().value, "false") << "the item waits for the queued sync";
  flushQueued();
  EXPECT_EQ(constant(3).data().value, "true");
  EXPECT_TRUE(toggle().value());
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&constant(3)});
}

TEST_F(TestConstant, CanHandleMultilineStr) {
  auto& strConst = constant(9);
  auto& strField = *Interaction::directChildren<shape::TextEdit>(strConst).at(0);
  h.typeInto(strField, "Hi!");
  h.key(Qt::Key_Return, Qt::ShiftModifier);
  QTest::keyClicks(&h.view(), "Some more stuff here");  // Do this to not select/overwrite the existing text
  h.key(Qt::Key_Return);

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_EQ(stored({1, 9}), "Hi!\nSome more stuff here");
  flushQueued();
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&strConst});
}

TEST_F(TestConstant, CommitsInsideBranch) {
  enter(field(20), "9.5");

  EXPECT_EQ(stored({1, 8, fluir::editor::THEN_BRANCH_ID, 20}), "9.5");
  flushQueued();
  EXPECT_EQ(constant(20).data().value, "9.5");
}

TEST_F(TestConstant, UndoRestoresLiteral) {
  const pt::ParseTree before = h.doc().tree();
  enter(field(1), "42");
  flushQueued();

  h.stack().undo();
  flushQueued();

  EXPECT_EQ(h.doc().tree(), before);
  EXPECT_EQ(field(1).toPlainText(), "-5");
}

TEST_F(TestConstant, UndoRestoresToggle) {
  const pt::ParseTree before = h.doc().tree();
  h.click(h.aim(toggle()));
  flushQueued();

  h.stack().undo();
  flushQueued();

  EXPECT_EQ(h.doc().tree(), before);
  EXPECT_FALSE(toggle().value());
}

TEST_F(TestConstant, RefusesLiteralNotFittingType) {
  for (const char* refused : {"4.2", "abc"}) {
    h.typeInto(field(1), refused);
    EXPECT_FALSE(field(1).isValid()) << refused;
    h.key(Qt::Key_Return);
    h.key(Qt::Key_Escape);
  }

  EXPECT_EQ(h.stack().count(), 0);
}

TEST_F(TestConstant, RefusesMalformedFloat) {
  h.typeInto(field(2), "2.5.1");
  EXPECT_FALSE(field(2).isValid());
  clickAway();

  EXPECT_EQ(h.stack().count(), 0);
}

TEST_F(TestConstant, AcceptsNamedNumericConstants) {
  for (const char* special : {"pi", "e", "sqrt(2)", "sqrt(3)", "inf", "ln(2)", "ln(10)"}) {
    enter(field(2), special);
    flushQueued();
    EXPECT_EQ(constant(2).data().value, special);
  }
}

TEST_F(TestConstant, ShowsPrettyTextUntilClicked) {
  const std::string symbol = fluir::editor::renderLiteral({.value = "inf", .typeTag = pt::Constant::F64});
  ASSERT_NE(symbol, "inf");

  enter(field(2), "inf");
  flushQueued();
  EXPECT_EQ(field(2).toPlainText().toStdString(), symbol);

  h.click(h.aim(field(2)));
  EXPECT_EQ(field(2).toPlainText(), "inf");
  EXPECT_EQ(field(2).textCursor().selectedText(), "inf");
  h.key(Qt::Key_Escape);
  EXPECT_EQ(field(2).toPlainText().toStdString(), symbol);

  enter(field(2), "1.5");
  flushQueued();
  EXPECT_EQ(field(2).toPlainText(), "1.5");
  h.stack().undo();
  flushQueued();
  EXPECT_EQ(field(2).toPlainText().toStdString(), symbol);
}

TEST_F(TestConstant, KeepsLongTextInsideNode) {
  const QRectF before = field(1).mapToParent(field(1).shape()).boundingRect();

  h.typeInto(field(1), "1234567890123456789012345678901234567890");

  EXPECT_EQ(field(1).mapToParent(field(1).shape()).boundingRect(), before);
  EXPECT_TRUE(constant(1).boundingRect().contains(before));
}

class TestConstantOnEachFixture : public testing::TestWithParam<std::filesystem::path> { };

TEST_P(TestConstantOnEachFixture, ShowsItsData) {
  Interaction h(GetParam().string());

  for (const auto* constant : testutil::all<diagram::Constant>(h.scene())) {
    const pt::Constant& data = constant->data();
    const bool isBool = data.typeTag == pt::Constant::BOOL;
    const auto toggles = Interaction::directChildren<shape::Toggle>(*constant);
    const auto fields = Interaction::directChildren<shape::LineEdit>(*constant);
    ASSERT_EQ(toggles.size(), isBool ? 1U : 0U) << data.id;
    ASSERT_EQ(fields.size(), isBool ? 0U : 1U) << data.id;
    if (isBool) {
      EXPECT_EQ(toggles[0]->value(), data.value == "true") << data.id;
    } else {
      EXPECT_EQ(fields[0]->toPlainText().toStdString(), fluir::editor::renderLiteral(data)) << data.id;
    }
  }
}

INSTANTIATE_TEST_SUITE_P(Test,
                         TestConstantOnEachFixture,
                         testing::ValuesIn(testutil::readWriteFixtures(true)),
                         testutil::fixtureName);
