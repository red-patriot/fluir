#include "editor/diagram/shape/text_edit.hpp"

#include <QTextDocument>
#include <string>

#include <gtest/gtest.h>

#include "diagram/shape/shape_harness.hpp"

namespace shape = fluir::editor::diagram::shape;
using fluir::editor::FieldLook;
using testutil::ShapeHarness;

namespace {
  struct Harness : ShapeHarness {
    Harness() { field.place(kPlaced); }

    testutil::Fake<std::string> fake;
    shape::TextEdit field{fake.hooks<shape::TextEditHooks>(), FieldLook::Text, ctx(), parent()};
  };
}  // namespace

TEST(TestShapeTextEdit, AddsNewlineOnShiftEnter) {
  Harness h;

  h.typeInto(h.field, "a");
  h.key(Qt::Key_Return, Qt::ShiftModifier);
  h.type("b");

  EXPECT_TRUE(h.field.hasFocus());
  EXPECT_EQ(h.field.toPlainText(), "a\nb");
  EXPECT_EQ(h.fake.sets, 0);
}

TEST(TestShapeTextEdit, CommitsOnEnter) {
  Harness h;

  h.typeInto(h.field, "a");
  h.key(Qt::Key_Return);

  EXPECT_FALSE(h.field.hasFocus());
  EXPECT_EQ(h.fake.sets, 1);
  EXPECT_EQ(h.fake.value, "a");
}

TEST(TestShapeTextEdit, DisplaysWithLineWrap) {
  Harness h;
  const double oneLine = h.field.document()->size().height();

  h.fake.value = "a long comment that cannot possibly fit on a single line of this field";
  h.field.refresh();

  EXPECT_EQ(h.field.toPlainText().toStdString(), h.fake.value);
  EXPECT_LE(h.field.document()->size().width(), ShapeHarness::kPlaced.w);
  EXPECT_GT(h.field.document()->size().height(), oneLine);
}
