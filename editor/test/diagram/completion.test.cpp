#include <QAbstractItemModel>
#include <QApplication>
#include <QLineEdit>
#include <QListView>
#include <QPointF>
#include <QStringList>
#include <QTest>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/core/intelligence.hpp"
#include "editor/core/scope_path.hpp"
#include "editor/diagram/add.hpp"
#include "editor/diagram/conditional.hpp"
#include "editor/diagram/function.hpp"
#include "editor/scene/completion_popup.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace pt = fluir::pt;
using fluir::editor::Completion;
using fluir::editor::Intelligence;
using fluir::editor::Vec2i;
using testutil::Interaction;

namespace {
  constexpr Vec2i POS_IN_BODY{60, 60};
  constexpr Vec2i POS_IN_BRANCH{70, 60};
  constexpr Vec2i POS_ON_BG{150, 20};

  fluir::editor::CompletionPopup* completions() {
    return dynamic_cast<fluir::editor::CompletionPopup*>(QApplication::activePopupWidget());
  }

  QStringList shown() {
    QStringList out;
    const QAbstractItemModel& model = *completions()->findChild<QListView*>()->model();
    for (int row = 0; row < model.rowCount(); ++row) {
      out << model.index(row, 0).data().toString();
    }
    return out;
  }

  template <typename T>
  QStringList labelsOf(const std::vector<Completion<T>>& options) {
    QStringList out;
    for (const Completion<T>& option : options) {
      out << QString::fromStdString(option.label);
    }
    return out;
  }

  template <typename T>
  T prototypeOf(const std::vector<Completion<T>>& options, const std::string& label) {
    for (const Completion<T>& option : options) {
      if (option.label == label) {
        return option.prototype;
      }
    }
    throw std::logic_error("no such completion");
  }

  // Right-clicks grid point `at` of `scope`.
  void contextClickIn(Interaction& h, const diagram::Scope& scope, Vec2i at) {
    h.contextClick(h.aimAt(scope.mapToScene(QPointF(at.x * h.unit(), at.y * h.unit()))));
  }

  void contextClickOnCanvas(Interaction& h, Vec2i at) {
    h.contextClick(h.aimAt(QPointF(at.x * h.unit(), at.y * h.unit())));
  }

  // Types `label` into the open popup and picks the top match.
  void pick(const std::string& label) {
    ASSERT_NE(completions(), nullptr);
    QLineEdit& filter = *completions()->findChild<QLineEdit*>();
    QTest::keyClicks(&filter, QString::fromStdString(label));
    QTest::keyClick(&filter, Qt::Key_Return);
  }

  struct Closer {
    ~Closer() {
      if (QWidget* open = completions()) {
        open->close();
      }
    }
  };

}  // namespace

TEST(TestCompletion, AFunctionBodyOffersItsCompletions) {
  Closer closer;
  Interaction h("interaction/fan_out.fl");

  contextClickIn(h, *h.find<diagram::Function>(1).body(), POS_IN_BODY);

  ASSERT_NE(completions(), nullptr);
  EXPECT_EQ(shown(), labelsOf(Intelligence{}.completionsAt(h.tree(), {1})));
}

TEST(TestCompletion, PickingInABodyAddsAtTheClickPoint) {
  Closer closer;
  pt::ParseTree expected;
  {
    Interaction twin("interaction/fan_out.fl");
    const pt::Node comment = prototypeOf(Intelligence{}.completionsAt(twin.tree(), {1}), "Comment");
    diagram::addNode(*twin.find<diagram::Function>(1).body(), comment, POS_IN_BODY);
    testutil::flushQueued();
    expected = twin.tree();
  }
  Interaction h("interaction/fan_out.fl");

  contextClickIn(h, *h.find<diagram::Function>(1).body(), POS_IN_BODY);
  pick("Comment");
  testutil::flushQueued();

  EXPECT_EQ(h.tree(), expected);
  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_TRUE(h.scene().selectedItems().isEmpty());
  EXPECT_EQ(completions(), nullptr);
}

TEST(TestCompletion, PickingInAVisibleBranchAddsToThatBranch) {
  Closer closer;
  const fluir::FullID then{1, 2, fluir::editor::THEN_BRANCH_ID};
  pt::ParseTree expected;
  {
    Interaction twin("interaction/ported_conditional.fl");
    const pt::Node comment = prototypeOf(Intelligence{}.completionsAt(twin.tree(), then), "Comment");
    diagram::addNode(*twin.find<diagram::Conditional>(2).thenBranch(), comment, POS_IN_BRANCH);
    testutil::flushQueued();
    expected = twin.tree();
  }
  Interaction h("interaction/ported_conditional.fl");
  const diagram::Scope& branch = *h.find<diagram::Conditional>(2).thenBranch();
  ASSERT_TRUE(branch.isVisible());

  contextClickIn(h, branch, POS_IN_BRANCH);
  ASSERT_NE(completions(), nullptr);
  EXPECT_EQ(shown(), labelsOf(Intelligence{}.completionsAt(h.tree(), then)));
  pick("Comment");
  testutil::flushQueued();

  EXPECT_EQ(h.tree(), expected);
}

TEST(TestCompletion, PickingOnTheCanvasAddsAtTheTopLevel) {
  Closer closer;
  pt::ParseTree expected;
  {
    Interaction twin("interaction/fan_out.fl");
    const pt::Declaration function = prototypeOf(Intelligence{}.topLevelCompletions(twin.tree()), "Function");
    diagram::addDeclaration(twin.scene(), function, POS_ON_BG);
    testutil::flushQueued();
    expected = twin.tree();
  }
  Interaction h("interaction/fan_out.fl");

  contextClickOnCanvas(h, POS_ON_BG);
  ASSERT_NE(completions(), nullptr);
  EXPECT_EQ(shown(), labelsOf(Intelligence{}.topLevelCompletions(h.tree())));
  pick("Function");
  testutil::flushQueued();

  EXPECT_EQ(h.tree(), expected);
  EXPECT_EQ(h.stack().count(), 1);
}

TEST(TestCompletion, AddsNodeInNodeBody) {
  Closer closer;
  Interaction h("interaction/fan_out.fl");
  const pt::ParseTree before = h.tree();

  contextClickIn(h, *h.find<diagram::Function>(1).body(), POS_IN_BODY);
  pick("Comment");

  const pt::ParseTree edited = h.doc().tree();
  EXPECT_NE(edited, before);
  EXPECT_EQ(h.tree(), before);
  testutil::flushQueued();
  EXPECT_EQ(h.tree(), edited);
}

TEST(TestCompletion, AddsNodeOutsideOtherNodes) {
  Closer closer;
  Interaction h("interaction/fan_out.fl");
  const pt::ParseTree before = h.tree();

  contextClickOnCanvas(h, POS_ON_BG);
  pick("Function");

  const pt::ParseTree edited = h.doc().tree();
  EXPECT_NE(edited, before);
  EXPECT_EQ(h.tree(), before);
  testutil::flushQueued();
  EXPECT_EQ(h.tree(), edited);
}

TEST(TestCompletion, EscapeAddsNothing) {
  Closer closer;
  Interaction h("interaction/fan_out.fl");
  const pt::ParseTree before = h.tree();

  contextClickIn(h, *h.find<diagram::Function>(1).body(), POS_IN_BODY);
  ASSERT_NE(completions(), nullptr);
  QTest::keyClick(completions()->findChild<QLineEdit*>(), Qt::Key_Escape);

  EXPECT_EQ(completions(), nullptr);
  EXPECT_EQ(h.tree(), before);
  EXPECT_EQ(h.stack().count(), 0);
}
