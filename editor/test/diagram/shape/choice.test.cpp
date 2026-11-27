#include "editor/diagram/shape/choice.hpp"

#include <QAction>
#include <QMenu>
#include <QStringList>
#include <QTest>
#include <string>

#include <gtest/gtest.h>

#include "diagram/shape/shape_harness.hpp"
#include "editor/scene/item_style.hpp"

namespace shape = fluir::editor::diagram::shape;
using fluir::editor::FieldLook;
using testutil::Interaction;
using testutil::ShapeHarness;

namespace {
  struct Harness : ShapeHarness {
    Harness() { choice.place(kPlaced); }

    testutil::Fake<std::string> fake{.value = "+"};
    shape::Choice choice{fake.hooks<shape::ChoiceHooks>(), {"+", "-", "*"}, FieldLook::Text, ctx(), parent()};
  };

  void pick(const QString& entry) {
    QMenu* menu = Interaction::popup();
    ASSERT_NE(menu, nullptr);
    for (QAction* action : menu->actions()) {
      if (action->text() == entry) {
        action->trigger();
      }
    }
    if (QMenu* open = Interaction::popup()) {
      open->close();
    }
  }

}  // namespace

TEST(TestShapeChoice, ClickingShowsOptions) {
  Harness h;

  h.click(h.aim(h.choice));

  EXPECT_EQ(h.fake.clicks, 1);
  ASSERT_NE(Interaction::popup(), nullptr);
  QStringList entries;
  for (const QAction* action : Interaction::popup()->actions()) {
    entries << action->text();
  }
  EXPECT_EQ(entries, (QStringList{"+", "-", "*"}));
}

TEST(TestShapeChoice, CanSetOptionOnSelect) {
  Harness h;

  h.click(h.aim(h.choice));
  pick("*");

  EXPECT_EQ(h.fake.sets, 1);
  EXPECT_EQ(h.fake.value, "*");
}

TEST(TestShapeChoice, ClickCurrentDoesntSet) {
  Harness h;

  h.click(h.aim(h.choice));
  pick("+");

  EXPECT_EQ(h.fake.sets, 0);
}

TEST(TestShapeChoice, CanDismissPopup) {
  Harness h;

  h.click(h.aim(h.choice));
  ASSERT_NE(Interaction::popup(), nullptr);
  QTest::keyClick(Interaction::popup(), Qt::Key_Escape);

  EXPECT_EQ(Interaction::popup(), nullptr);
  EXPECT_EQ(h.fake.sets, 0);
}

TEST(TestShapeChoice, IgnoresRightClick) {
  Harness h;

  h.click(h.aim(h.choice), Qt::RightButton);

  EXPECT_EQ(h.fake.clicks, 0);
  EXPECT_EQ(Interaction::popup(), nullptr);
}

TEST(TestShapeChoice, RefreshShowsTheCurrentValue) {
  Harness h;
  EXPECT_EQ(h.choice.text(), "+");

  h.fake.value = "-";
  h.choice.refresh();

  EXPECT_EQ(h.choice.text(), "-");
}
