#include <QAction>
#include <QMenu>
#include <QPoint>
#include <QPointF>
#include <QStringList>
#include <QTest>
#include <QUndoCommand>
#include <stdexcept>
#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/commands/add_port.hpp"
#include "editor/commands/delete_port.hpp"
#include "editor/diagram/conditional.hpp"
#include "editor/diagram/conduit.hpp"
#include "editor/diagram/constant.hpp"
#include "editor/diagram/function.hpp"
#include "editor/diagram/move_grip.hpp"
#include "editor/diagram/parameter.hpp"
#include "editor/diagram/port.hpp"
#include "editor/diagram/return.hpp"
#include "editor/document/ids.hpp"
#include "editor/view/draw/conditional.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace draw = fluir::editor::draw;
namespace pt = fluir::pt;
using testutil::Interaction;

namespace {
  constexpr draw::PortRef CONDITION{};
  constexpr draw::PortRef FIRST_INPUT{.output = false, .index = 1};

  QStringList entries(const QMenu& menu) {
    QStringList out;
    for (const QAction* action : menu.actions()) {
      if (!action->isSeparator()) {
        out << action->text();
      }
    }
    return out;
  }

  QAction* entry(const QString& text) {
    QMenu* menu = Interaction::popup();
    if (menu == nullptr) {
      throw std::logic_error("no menu open");
    }
    for (QAction* action : menu->actions()) {
      if (action->text() == text) {
        return action;
      }
    }
    throw std::logic_error("no such entry");
  }

  void pick(const QString& text) {
    entry(text)->trigger();
    if (QMenu* open = Interaction::popup()) {
      open->close();
    }
  }

  pt::FunctionDecl& fnOf(pt::ParseTree& tree) { return std::get<pt::FunctionDecl>(tree.declarations.at(1)); }

  template <typename Make>
  pt::ParseTree afterPushing(const std::string& fixture, Make make) {
    Interaction twin{fixture};
    twin.stack().push(make(twin));
    return twin.tree();
  }

  QPoint headerOf(Interaction& h, const QGraphicsItem& container) {
    const QRectF frame = container.sceneBoundingRect();
    return h.aim(container, QPointF(-frame.width() / 4, h.ctx().layout.headerH() / 2 - frame.height() / 2));
  }

  diagram::Port& portOf(diagram::Conditional& conditional, draw::PortRef ref) {
    for (diagram::Port* port : conditional.wallPorts()) {
      if (port->ref() == ref) {
        return *port;
      }
    }
    throw std::logic_error("no such port");
  }

}  // namespace

TEST(TestContextMenu, AFunctionsHeaderSelectsItAndOffersItsEdits) {
  Interaction h{"interaction/wired_function.fl"};
  auto& function = h.find<diagram::Function>(1);

  h.contextClick(headerOf(h, function));

  ASSERT_NE(Interaction::popup(), nullptr);
  EXPECT_EQ(entries(*Interaction::popup()), (QStringList{"Add parameter", "Add return", "Delete"}));
  EXPECT_FALSE(entry("Add return")->isEnabled());
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&function});
}

TEST(TestContextMenu, AFunctionsMoveGripOpensTheSameMenu) {
  Interaction h{"interaction/wired_function.fl"};

  h.contextClick(h.aim(*Interaction::directChildren<diagram::MoveGrip>(h.find<diagram::Function>(1)).at(0)));

  ASSERT_NE(Interaction::popup(), nullptr);
  EXPECT_EQ(entries(*Interaction::popup()), (QStringList{"Add parameter", "Add return", "Delete"}));
}

TEST(TestContextMenu, CanAddParameter) {
  Interaction h{"interaction/wired_function.fl"};
  const pt::ParseTree before = h.tree();
  pt::ParseTree expected = before;
  const fluir::ID id = fluir::editor::nextId(before, {1});
  fnOf(expected).input->parameters.push_back({.id = id, .name = "param2", .typeName = "I32"});

  h.contextClick(headerOf(h, h.find<diagram::Function>(1)));
  pick("Add parameter");

  EXPECT_EQ(h.doc().tree(), expected);
  EXPECT_EQ(h.tree(), before);
  testutil::flushQueued();
  EXPECT_EQ(h.tree(), expected);
  EXPECT_EQ(h.stack().count(), 1);
}

TEST(TestContextMenu, CanAddReturnToFunction) {
  Interaction h{"read/function_with_input_only.fl"};
  const pt::ParseTree before = h.tree();
  pt::ParseTree expected = before;
  const fluir::ID id = fluir::editor::nextId(before, {1});
  fnOf(expected).output = pt::FunctionOutputBlock{.ret = pt::FunctionReturn{.id = id, .typeName = "I32"}};

  h.contextClick(headerOf(h, h.find<diagram::Function>(1)));
  ASSERT_TRUE(entry("Add return")->isEnabled());
  pick("Add return");

  EXPECT_EQ(h.doc().tree(), expected);
  EXPECT_EQ(h.tree(), before);
  testutil::flushQueued();
  EXPECT_EQ(h.tree(), expected);
}

TEST(TestContextMenu, AConditionalsHeaderSelectsItAndOffersItsEdits) {
  Interaction h{"interaction/ported_conditional.fl"};
  auto& conditional = h.find<diagram::Conditional>(2);

  h.contextClick(headerOf(h, conditional));

  ASSERT_NE(Interaction::popup(), nullptr);
  EXPECT_EQ(entries(*Interaction::popup()), (QStringList{"Add input", "Add output", "Delete"}));
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&conditional});
}

TEST(TestContextMenu, AddInputAndAddOutputPushAddPort) {
  for (const bool output : {false, true}) {
    const pt::ParseTree expected = afterPushing("interaction/ported_conditional.fl", [output](Interaction& twin) {
      return new fluir::editor::AddPort(twin.find<diagram::Conditional>(2), output);
    });
    Interaction h{"interaction/ported_conditional.fl"};

    h.contextClick(headerOf(h, h.find<diagram::Conditional>(2)));
    pick(output ? "Add output" : "Add input");

    EXPECT_EQ(h.tree(), expected) << (output ? "output" : "input");
  }
}

TEST(TestContextMenu, DeletePortPushesDeletePort) {
  const pt::ParseTree expected = afterPushing("interaction/ported_conditional.fl", [](Interaction& twin) {
    return new fluir::editor::DeletePort(twin.find<diagram::Conditional>(2), FIRST_INPUT);
  });
  Interaction h{"interaction/ported_conditional.fl"};
  auto& conditional = h.find<diagram::Conditional>(2);

  h.contextClick(h.aim(portOf(conditional, FIRST_INPUT)));
  ASSERT_NE(Interaction::popup(), nullptr);
  EXPECT_EQ(entries(*Interaction::popup()), QStringList{"Delete port"});
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&conditional});
  pick("Delete port");

  EXPECT_EQ(h.tree(), expected);
}

TEST(TestContextMenu, TheConditionPortOffersNoMenu) {
  Interaction h{"interaction/ported_conditional.fl"};
  const pt::ParseTree before = h.tree();

  h.contextClick(h.aim(portOf(h.find<diagram::Conditional>(2), CONDITION)));

  EXPECT_EQ(Interaction::popup(), nullptr);
  EXPECT_EQ(h.tree(), before);
}

TEST(TestContextMenu, CanDeleteParameter) {
  Interaction h{"interaction/wired_function.fl"};
  const pt::ParseTree before = h.tree();
  pt::ParseTree expected = before;
  fnOf(expected).input->parameters.clear();
  fnOf(expected).body.conduits.erase(6);

  h.contextClick(h.aim(h.find<diagram::Parameter>(2)));
  ASSERT_NE(Interaction::popup(), nullptr);
  EXPECT_EQ(entries(*Interaction::popup()), QStringList{"Delete"});
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&h.find<diagram::Function>(1)});
  pick("Delete");

  EXPECT_EQ(h.doc().tree(), expected);
  EXPECT_EQ(h.tree(), before);
  testutil::flushQueued();
  EXPECT_EQ(h.tree(), expected);
}

TEST(TestContextMenu, CanDeleteReturn) {
  Interaction h{"interaction/wired_function.fl"};
  const pt::ParseTree before = h.tree();
  pt::ParseTree expected = before;
  fnOf(expected).output->ret.reset();
  fnOf(expected).body.conduits.erase(7);

  h.contextClick(h.aim(h.find<diagram::Return>(9)));
  pick("Delete");

  EXPECT_EQ(h.doc().tree(), expected);
  EXPECT_EQ(h.tree(), before);
  testutil::flushQueued();
  EXPECT_EQ(h.tree(), expected);
}

TEST(TestContextMenu, DeleteOnANodeMatchesTheDeleteKey) {
  pt::ParseTree expected;
  {
    Interaction twin{"interaction/fan_out.fl"};
    twin.select(twin.find<diagram::Constant>(1));
    twin.key(Qt::Key_Delete);
    testutil::flushQueued();
    expected = twin.tree();
  }
  Interaction h{"interaction/fan_out.fl"};
  auto& constant = h.find<diagram::Constant>(1);

  h.contextClick(h.body(constant));
  ASSERT_NE(Interaction::popup(), nullptr);
  EXPECT_EQ(entries(*Interaction::popup()), QStringList{"Delete"});
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&constant});
  pick("Delete");
  testutil::flushQueued();

  EXPECT_EQ(h.tree(), expected);
  EXPECT_EQ(h.stack().count(), 1);
}

TEST(TestContextMenu, CanDeleteNode) {
  Interaction h{"interaction/fan_out.fl"};
  const pt::ParseTree before = h.tree();
  pt::ParseTree expected = before;
  auto& body = std::get<pt::FunctionDecl>(expected.declarations.at(1)).body;
  body.nodes.erase(1);
  body.conduits.erase(4);

  h.contextClick(h.body(h.find<diagram::Constant>(1)));
  pick("Delete");

  EXPECT_EQ(h.doc().tree(), expected);
  EXPECT_EQ(h.tree(), before);
  testutil::flushQueued();
  EXPECT_EQ(h.tree(), expected);
}

TEST(TestContextMenu, CanDeleteConduit) {
  Interaction h{"interaction/fan_out.fl"};
  const pt::ParseTree before = h.tree();
  pt::ParseTree expected = before;
  std::get<pt::FunctionDecl>(expected.declarations.at(1)).body.conduits.erase(6);
  auto& conduit = h.find<diagram::Conduit>(6);

  h.contextClick(h.aim(conduit));
  ASSERT_NE(Interaction::popup(), nullptr);
  EXPECT_EQ(entries(*Interaction::popup()), QStringList{"Delete"});
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&conduit});
  pick("Delete");

  EXPECT_EQ(h.doc().tree(), expected);
  EXPECT_EQ(h.tree(), before);
  testutil::flushQueued();
  EXPECT_EQ(h.tree(), expected);
}

TEST(TestContextMenu, CanDismissMenu) {
  Interaction h{"interaction/fan_out.fl"};
  const pt::ParseTree before = h.tree();

  h.contextClick(h.body(h.find<diagram::Constant>(1)));
  ASSERT_NE(Interaction::popup(), nullptr);
  QTest::keyClick(Interaction::popup(), Qt::Key_Escape);

  EXPECT_EQ(Interaction::popup(), nullptr);
  EXPECT_EQ(h.tree(), before);
  EXPECT_EQ(h.stack().count(), 0);
}
