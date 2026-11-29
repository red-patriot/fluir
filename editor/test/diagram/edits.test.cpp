#include "editor/diagram/edits.hpp"

#include <QAction>
#include <QMenu>
#include <QPoint>
#include <QStringList>
#include <QTest>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "editor/diagram/edit_target.hpp"
#include "interaction.hpp"

// Edits work on any EditTarget, so any item can host them.

namespace {

  namespace diagram = fluir::editor::diagram;
  using testutil::Interaction;

  // A target that offers `offered` and records what is committed to it.
  struct Recorder : diagram::EditTarget {
    std::string value;
    std::vector<std::string> offered;
    std::vector<std::string> commits;

    std::string current() const override { return value; }
    bool validate(std::string_view) const override { return true; }
    std::vector<std::string> options() const override { return offered; }
    void commit(std::string_view text) override { commits.emplace_back(text); }
  };

  QStringList entries(const QMenu& menu) {
    QStringList out;
    for (const QAction* action : menu.actions()) {
      out << action->text();
    }
    return out;
  }

}  // namespace

TEST(Pick, OffersTheTargetsOptionsAndCommitsThePickedOne) {
  Interaction h("read/simple_binary_expr.fl");
  Recorder target;
  target.value = "a";
  target.offered = {"a", "b"};

  diagram::pick(target, h.view().mapToGlobal(QPoint{}));
  QMenu* menu = Interaction::popup();
  ASSERT_NE(menu, nullptr);
  EXPECT_EQ(entries(*menu), (QStringList{"a", "b"}));
  menu->actions().back()->trigger();
  if (QMenu* open = Interaction::popup()) {
    open->close();
  }

  EXPECT_EQ(target.commits, std::vector<std::string>{"b"});
}

TEST(Pick, DismissingCommitsNothing) {
  Interaction h("read/simple_binary_expr.fl");
  Recorder target;
  target.offered = {"a", "b"};

  diagram::pick(target, h.view().mapToGlobal(QPoint{}));
  ASSERT_NE(Interaction::popup(), nullptr);
  QTest::keyClick(Interaction::popup(), Qt::Key_Escape);

  EXPECT_EQ(Interaction::popup(), nullptr);
  EXPECT_TRUE(target.commits.empty());
}
