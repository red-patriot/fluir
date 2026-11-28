#include "editor/diagram/shape/line_edit.hpp"

#include <QTextCursor>
#include <string>

#include <gtest/gtest.h>

#include "diagram/shape/shape_harness.hpp"

namespace shape = fluir::editor::diagram::shape;
using fluir::editor::FieldLook;
using testutil::ShapeHarness;

namespace {
  struct Harness : ShapeHarness {
    Harness() { field.place(kPlaced); }

    shape::LineEditHooks hooks() {
      auto out = fake.hooks<shape::LineEditHooks>();
      out.accepts = [](const std::string& text) { return text.find('x') == std::string::npos; };
      out.display = [this] { return "[" + fake.value + "]"; };
      return out;
    }

    testutil::Fake<std::string> fake{.value = "-5"};
    shape::LineEdit field{hooks(), FieldLook::Text, ctx(), parent()};
  };

}  // namespace

TEST(TestShapeLineEdit, ShowsValue) {
  ShapeHarness h;
  testutil::Fake<std::string> fake{.value = "name"};
  const shape::LineEdit field{fake.hooks<shape::LineEditHooks>(), FieldLook::Text, h.ctx(), h.parent()};

  EXPECT_EQ(field.toPlainText(), "name");
}

TEST(TestShapeLineEdit, ShowsPrettyTextIfSet) {
  Harness h;

  EXPECT_EQ(h.field.toPlainText(), "[-5]");
  EXPECT_TRUE(h.field.isValid());
}

TEST(TestShapeLineEdit, ClickSelectsRawText) {
  Harness h;

  h.click(h.aim(h.field));

  EXPECT_TRUE(h.field.hasFocus());
  EXPECT_EQ(h.fake.clicks, 1);
  EXPECT_EQ(h.field.toPlainText(), "-5");
  EXPECT_EQ(h.field.textCursor().selectedText(), "-5");
}

TEST(TestShapeLineEdit, CommitsOnEnter) {
  Harness h;

  h.typeInto(h.field, "42");
  h.key(Qt::Key_Return);

  EXPECT_FALSE(h.field.hasFocus());
  EXPECT_EQ(h.fake.sets, 1);
  EXPECT_EQ(h.fake.value, "42");
}

TEST(TestShapeLineEdit, NoDoubleSetWhenValueUpdatesLate) {
  Harness h;
  h.fake.applies = false;

  h.typeInto(h.field, "42");
  h.key(Qt::Key_Return);

  EXPECT_EQ(h.fake.sets, 1);
}

TEST(TestShapeLineEdit, RefreshAfterASetShowsTheNewValue) {
  Harness h;

  h.typeInto(h.field, "42");
  h.key(Qt::Key_Return);
  h.field.refresh();

  EXPECT_EQ(h.field.toPlainText(), "[42]");
}

TEST(TestShapeLineEdit, CancelsOnEsc) {
  Harness h;

  h.typeInto(h.field, "42");
  h.key(Qt::Key_Escape);

  EXPECT_FALSE(h.field.hasFocus());
  EXPECT_EQ(h.field.toPlainText(), "[-5]");
  EXPECT_EQ(h.fake.sets, 0);
}

TEST(TestShapeLineEdit, CommitsOnClickOutIfValid) {
  Harness h;

  h.typeInto(h.field, "42");
  h.clickAway();

  EXPECT_EQ(h.fake.sets, 1);
  EXPECT_EQ(h.fake.value, "42");
}

TEST(TestShapeLineEdit, DiscardsOnClickOutIfInvalid) {
  Harness h;

  h.typeInto(h.field, "x");
  h.clickAway();

  EXPECT_EQ(h.fake.sets, 0);
  EXPECT_EQ(h.field.toPlainText(), "[-5]");
  EXPECT_TRUE(h.field.isValid());
}

TEST(TestShapeLineEdit, ShowsWhileInvalid) {
  Harness h;

  h.typeInto(h.field, "4");
  EXPECT_TRUE(h.field.isValid());
  h.type("x");
  EXPECT_FALSE(h.field.isValid());
  h.key(Qt::Key_Return);

  EXPECT_TRUE(h.field.hasFocus());
  EXPECT_EQ(h.fake.sets, 0);
}

TEST(TestShapeLineEdit, NoSetWhenUnchanged) {
  Harness h;

  h.typeInto(h.field, "-5");
  h.key(Qt::Key_Return);

  EXPECT_FALSE(h.field.hasFocus());
  EXPECT_EQ(h.fake.sets, 0);
}

TEST(TestShapeLineEdit, CommitsOnShiftEnter) {
  Harness h;

  h.typeInto(h.field, "4");
  h.key(Qt::Key_Return, Qt::ShiftModifier);

  EXPECT_EQ(h.fake.value, "4");
  EXPECT_FALSE(h.field.hasFocus());
}

TEST(TestShapeLineEdit, DraftEditPersistsAcrossRefresh) {
  Harness h;

  h.typeInto(h.field, "42");
  h.fake.value = "7";
  h.field.refresh();

  EXPECT_TRUE(h.field.hasFocus());
  EXPECT_EQ(h.field.toPlainText(), "42");
  h.clickAway();
  EXPECT_EQ(h.fake.sets, 1);
  EXPECT_EQ(h.fake.value, "42");
}

// TODO DM
TEST(TestShapeLineEdit, ItsBoundsStayThePlacedRectHoweverLongTheText) {
  Harness h;
  const QRectF placed(0, 0, ShapeHarness::kPlaced.w, ShapeHarness::kPlaced.h);
  EXPECT_EQ(h.field.boundingRect(), placed);

  h.typeInto(h.field, "1234567890123456789012345678901234567890");

  EXPECT_EQ(h.field.boundingRect(), placed);
  EXPECT_EQ(h.field.shape().boundingRect(), placed);
  EXPECT_TRUE(h.field.flags().testFlag(QGraphicsItem::ItemClipsToShape));
}
