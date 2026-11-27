#include "editor/diagram/shape/toggle.hpp"

#include <gtest/gtest.h>

#include "diagram/shape/shape_harness.hpp"

namespace shape = fluir::editor::diagram::shape;
using testutil::ShapeHarness;

namespace {
  struct Harness : ShapeHarness {
    Harness() { toggle.place(kPlaced); }

    testutil::Fake<bool> fake;
    shape::Toggle toggle{fake.hooks<shape::ToggleHooks>(), ctx(), parent()};
  };
}  // namespace

TEST(TestShapeToggle, ClickNegatesValue) {
  Harness h;

  h.click(h.aim(h.toggle));

  EXPECT_EQ(h.fake.sets, 1);
  EXPECT_TRUE(h.fake.value);
  EXPECT_EQ(h.fake.clicks, 1);
}

// TODO DM
TEST(TestShapeToggle, IgnoresRightClicks) {
  Harness h;

  h.click(h.aim(h.toggle), Qt::RightButton);

  EXPECT_EQ(h.fake.sets, 0);
  EXPECT_EQ(h.fake.clicks, 0);
}

TEST(TestShapeToggle, RefreshShowsCurrentValue) {
  Harness h;
  EXPECT_FALSE(h.toggle.value());

  h.fake.value = true;
  h.toggle.refresh();

  EXPECT_TRUE(h.toggle.value());
}
