#include "editor/diagram/call.hpp"

#include <cstddef>
#include <filesystem>
#include <QString>
#include <string>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/diagram/function.hpp"
#include "editor/diagram/shape/line_edit.hpp"
#include "editor/document/tree_path.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace shape = fluir::editor::diagram::shape;
namespace pt = fluir::pt;
using fluir::editor::elementAt;
using testutil::flushQueued;
using testutil::Interaction;

class TestCall : public testing::Test {
 protected:
  diagram::Call& call() { return h.find<diagram::Call>(6); }
  shape::LineEdit& field(std::size_t i) { return *Interaction::directChildren<shape::LineEdit>(call()).at(i); }
  const pt::Call& stored() { return *elementAt<pt::Call>(h.doc().tree(), {1, 6}); }
  void enter(const QGraphicsItem& field, const QString& text) {
    h.typeInto(field, text);
    h.key(Qt::Key_Return);
  }
  void clickAway() { h.click(h.aimAt(h.find<diagram::Function>(1).sceneBoundingRect().topLeft() - QPointF(20, 20))); }

  Interaction h{"interaction/leaf_edits.fl"};
};

TEST_F(TestCall, CommitsTheTarget) {
  enter(field(0), "sum");

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_EQ(stored().target, "sum");
  EXPECT_EQ(call().data().target, "add") << "the item waits for the queued sync";
  flushQueued();
  EXPECT_EQ(call().data().target, "sum");
  EXPECT_EQ(field(0).toPlainText(), "sum");
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&call()});
}

TEST_F(TestCall, RenamesOnlyTheEditedArgument) {
  enter(field(2), "rhs");

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_EQ(stored().arguments.at(1).name, "rhs");
  EXPECT_EQ(call().data().arguments.at(1).name, "b") << "the item waits for the queued sync";
  flushQueued();
  EXPECT_EQ(call().data().arguments.at(0).name, "a");
  EXPECT_EQ(call().data().arguments.at(1).name, "rhs");
  EXPECT_EQ(field(2).toPlainText(), "rhs");
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&call()});
}

TEST_F(TestCall, RefusesATargetThatIsNotAnIdentifier) {
  h.typeInto(field(0), "a-b");
  EXPECT_FALSE(field(0).isValid());
  clickAway();

  EXPECT_EQ(h.stack().count(), 0);
}

class TestCallOnEachFixture : public testing::TestWithParam<std::filesystem::path> { };

TEST_P(TestCallOnEachFixture, ShowsItsData) {
  Interaction h(GetParam().string());

  for (const auto* call : testutil::all<diagram::Call>(h.scene())) {
    const auto fields = Interaction::directChildren<shape::LineEdit>(*call);
    ASSERT_EQ(fields.size(), call->data().arguments.size() + 1) << call->id();
    EXPECT_EQ(fields[0]->toPlainText().toStdString(), call->data().target);
    for (const pt::Call::Argument& arg : call->data().arguments) {
      EXPECT_EQ(fields.at(static_cast<std::size_t>(arg.index) + 1)->toPlainText().toStdString(), arg.name);
    }
  }
}

INSTANTIATE_TEST_SUITE_P(Test,
                         TestCallOnEachFixture,
                         testing::ValuesIn(testutil::readWriteFixtures(true)),
                         testutil::fixtureName);
