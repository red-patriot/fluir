#include "editor/diagram/comment.hpp"

#include <filesystem>
#include <QString>
#include <QTest>
#include <string>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/diagram/shape/text_edit.hpp"
#include "editor/document/tree_path.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace shape = fluir::editor::diagram::shape;
namespace pt = fluir::pt;
using fluir::editor::elementAt;
using testutil::flushQueued;
using testutil::Interaction;

class TestComment : public testing::Test {
 protected:
  diagram::Comment& comment() { return h.find<diagram::Comment>(7); }
  shape::TextEdit& field() { return *Interaction::directChildren<shape::TextEdit>(comment()).at(0); }
  void enter(const QGraphicsItem& field, const QString& text) {
    h.typeInto(field, text);
    h.key(Qt::Key_Return);
  }

  Interaction h{"interaction/leaf_edits.fl"};
};

TEST_F(TestComment, CommitsMultipleLines) {
  h.typeInto(field(), "a");
  h.key(Qt::Key_Return, Qt::ShiftModifier);
  QTest::keyClicks(&h.view(), "b");
  h.key(Qt::Key_Return);

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_EQ(elementAt<pt::Comment>(h.doc().tree(), {1, 7})->text, "a\nb");
  EXPECT_EQ(comment().data().text, "hello") << "the item waits for the queued sync";
  flushQueued();
  EXPECT_EQ(comment().data().text, "a\nb");
  EXPECT_EQ(field().toPlainText(), "a\nb");
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&comment()});
}

TEST_F(TestComment, UndoRestoresTheText) {
  const pt::ParseTree before = h.doc().tree();
  enter(field(), "bye");
  flushQueued();

  h.stack().undo();
  flushQueued();

  EXPECT_EQ(h.doc().tree(), before);
  EXPECT_EQ(field().toPlainText(), "hello");
}

// TODO DM
class TestCommentOnEachFixture : public testing::TestWithParam<std::filesystem::path> { };

TEST_P(TestCommentOnEachFixture, ShowsItsData) {
  Interaction h(GetParam().string());

  for (const auto* comment : testutil::all<diagram::Comment>(h.scene())) {
    const auto fields = Interaction::directChildren<shape::TextEdit>(*comment);
    ASSERT_EQ(fields.size(), 1U) << comment->id();
    EXPECT_EQ(fields[0]->toPlainText().toStdString(), comment->data().text) << comment->id();
  }
}

INSTANTIATE_TEST_SUITE_P(Test,
                         TestCommentOnEachFixture,
                         testing::ValuesIn(testutil::readWriteFixtures(true)),
                         testutil::fixtureName);
