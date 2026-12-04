#include "editor/diagram/function.hpp"

#include <cstddef>
#include <filesystem>
#include <memory>
#include <QAction>
#include <QMenu>
#include <QString>
#include <QStringList>
#include <QTest>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/core/choices.hpp"
#include "editor/diagram/conduit.hpp"
#include "editor/diagram/parameter.hpp"
#include "editor/diagram/return.hpp"
#include "editor/diagram/shape/choice.hpp"
#include "editor/diagram/shape/line_edit.hpp"
#include "editor/document/doc_command.hpp"
#include "editor/document/ids.hpp"
#include "editor/document/tree_path.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace shape = fluir::editor::diagram::shape;
namespace pt = fluir::pt;
using fluir::editor::elementAt;
using testutil::flushQueued;
using testutil::Interaction;

namespace {
  shape::LineEdit& nameOf(const QGraphicsItem& item) {
    return *Interaction::directChildren<shape::LineEdit>(item).at(0);
  }

  shape::Choice& typeOf(const QGraphicsItem& item) { return *Interaction::directChildren<shape::Choice>(item).at(0); }

  std::string shown(const shape::LineEdit& field) { return field.toPlainText().toStdString(); }

  const pt::FunctionDecl& stored(Interaction& h) { return *elementAt<pt::FunctionDecl>(h.doc().tree(), {1}); }

  void enter(Interaction& h, const QGraphicsItem& field, const QString& text) {
    h.typeInto(field, text);
    h.key(Qt::Key_Return);
  }

  void clickAway(Interaction& h) {
    h.click(h.aimAt(h.find<diagram::Function>(1).sceneBoundingRect().topLeft() - QPointF(20, 20)));
  }

  /** The entries of the menu that clicking `field` opens. */
  QStringList offeredBy(Interaction& h, const QGraphicsItem& field) {
    h.click(h.aim(field));
    QStringList out;
    if (QMenu* menu = Interaction::popup()) {
      for (const QAction* action : menu->actions()) {
        out << action->text();
      }
      menu->close();
    }
    return out;
  }

  QStringList builtins() {
    QStringList out;
    for (const std::string& type : fluir::editor::builtinTypes()) {
      out << QString::fromStdString(type);
    }
    return out;
  }

  /** Right-clicks point, then selects text from the menu. */
  void pickAt(Interaction& h, QPoint point, const QString& text) {
    h.contextClick(point);
    if (QMenu* menu = Interaction::popup()) {
      for (QAction* action : menu->actions()) {
        if (action->text() == text) {
          action->trigger();
          if (QMenu* open = Interaction::popup()) {
            open->close();
          }
          return;
        }
      }
    }
    throw std::logic_error("no such menu entry");
  }

  /** Returns a point on the function's header. */
  QPoint headerOf(Interaction& h, const diagram::Function& function) {
    const QRectF frame = function.sceneBoundingRect();
    return h.aim(function, QPointF(-frame.width() / 4, h.ctx().layout.headerH() / 2 - frame.height() / 2));
  }

  class SwapParams : public fluir::editor::DocCommand {
   public:
    void execute(pt::ParseTree& tree) override { swap(tree); }
    void undo(pt::ParseTree& tree) override { swap(tree); }

   private:
    static void swap(pt::ParseTree& tree) {
      auto& params = elementAt<pt::FunctionDecl>(tree, {1})->input->parameters;
      std::swap(params.at(0), params.at(1));
    }
  };
}  // namespace

TEST(TestFunction, CanCommitDeclName) {
  Interaction h("interaction/two_params.fl");
  auto& function = h.find<diagram::Function>(1);

  enter(h, nameOf(function), "renamed");

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_EQ(stored(h).name, "renamed");
  EXPECT_EQ(function.signature().name, "f") << "the item waits for the queued sync";
  flushQueued();
  EXPECT_EQ(function.signature().name, "renamed");
  EXPECT_EQ(shown(nameOf(function)), "renamed");
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&function});
}

TEST(TestFunction, RefusesInvalidDeclName) {
  Interaction h("interaction/two_params.fl");
  shape::LineEdit& name = nameOf(h.find<diagram::Function>(1));

  h.typeInto(name, "1bad");
  EXPECT_FALSE(name.isValid());
  clickAway(h);

  EXPECT_EQ(h.stack().count(), 0);
}

TEST(TestFunction, CanUndoNameEdit) {
  Interaction h("interaction/two_params.fl");
  auto& function = h.find<diagram::Function>(1);
  enter(h, nameOf(function), "renamed");
  flushQueued();

  h.stack().undo();
  flushQueued();

  EXPECT_EQ(stored(h).name, "f");
  EXPECT_EQ(shown(nameOf(function)), "f");
}

TEST(TestFunction, CanRenameParam) {
  Interaction h("read/function_with_input_only.fl");
  auto& function = h.find<diagram::Function>(1);
  auto& second = h.find<diagram::Parameter>(3);

  enter(h, nameOf(second), "rhs");

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_EQ(stored(h).input->parameters.at(1).name, "rhs");
  EXPECT_EQ(function.signature().input->parameters.at(1).name, "b") << "the item waits for the queued sync";
  flushQueued();
  EXPECT_EQ(stored(h).input->parameters.at(0).name, "a");
  EXPECT_EQ(shown(nameOf(h.find<diagram::Parameter>(2))), "a");
  EXPECT_EQ(shown(nameOf(second)), "rhs");
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&function});
}

TEST(TestFunction, RefusesInvalidParamName) {
  Interaction h("read/function_with_input_only.fl");
  shape::LineEdit& name = nameOf(h.find<diagram::Parameter>(2));

  h.typeInto(name, "not valid");
  EXPECT_FALSE(name.isValid());
  clickAway(h);

  EXPECT_EQ(h.stack().count(), 0);
}

TEST(TestFunction, CanPickParamType) {
  Interaction h("read/function_with_input_only.fl");
  auto& function = h.find<diagram::Function>(1);
  shape::Choice& type = typeOf(h.find<diagram::Parameter>(3));

  EXPECT_EQ(offeredBy(h, type), builtins());
  h.choose(type, "U8");

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_EQ(stored(h).input->parameters.at(0).typeName, "I32");
  EXPECT_EQ(stored(h).input->parameters.at(1).typeName, "U8");
  flushQueued();
  EXPECT_EQ(type.text(), "U8");
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&function});
}

TEST(TestFunction, CanPickReturnType) {
  Interaction h("read/function_with_output_only.fl");
  auto& function = h.find<diagram::Function>(1);
  shape::Choice& type = typeOf(h.find<diagram::Return>(4));

  EXPECT_EQ(offeredBy(h, type), builtins());
  h.choose(type, "BOOL");

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_EQ(stored(h).output->ret->typeName, "BOOL");
  flushQueued();
  EXPECT_EQ(type.text(), "BOOL");
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&function});
}

TEST(TestFunction, CanEditAfterReorderParam) {
  Interaction h("interaction/two_params.fl");
  auto& function = h.find<diagram::Function>(1);
  h.doc().push(std::make_unique<SwapParams>());
  flushQueued();
  const diagram::Parameter& secondRow = *function.parameters().at(1);
  ASSERT_EQ(secondRow.id(), 2);

  enter(h, nameOf(secondRow), "moved");
  flushQueued();
  h.choose(typeOf(secondRow), "U8");
  flushQueued();

  const auto& params = stored(h).input->parameters;
  EXPECT_EQ(params.at(0), (pt::FunctionParameter{.id = 3, .name = "y", .typeName = "I32"}));
  EXPECT_EQ(params.at(1), (pt::FunctionParameter{.id = 2, .name = "moved", .typeName = "U8"}));
}

TEST(TestFunction, CanAddParameter) {
  Interaction h("interaction/wired_function.fl");
  auto& function = h.find<diagram::Function>(1);
  const fluir::ID id = fluir::editor::nextId(h.doc().tree(), {1});

  pickAt(h, headerOf(h, function), "Add parameter");

  EXPECT_EQ(h.stack().count(), 1);
  ASSERT_EQ(stored(h).input->parameters.size(), 2U);
  EXPECT_EQ(stored(h).input->parameters.back(), (pt::FunctionParameter{.id = id, .name = "param2", .typeName = "I32"}));
  EXPECT_EQ(function.parameters().size(), 1U) << "the item waits for the queued sync";
  flushQueued();
  ASSERT_EQ(function.parameters().size(), 2U);
  EXPECT_EQ(shown(nameOf(*function.parameters().back())), "param2");
  EXPECT_NO_THROW(Interaction::terminalOf(h.find<diagram::Parameter>(id), true, 0));
}

TEST(TestFunction, CanAddReturn) {
  Interaction h("read/function_with_input_only.fl");
  auto& function = h.find<diagram::Function>(1);
  const fluir::ID id = fluir::editor::nextId(h.doc().tree(), {1});

  pickAt(h, headerOf(h, function), "Add return");

  EXPECT_EQ(h.stack().count(), 1);
  ASSERT_TRUE(stored(h).output && stored(h).output->ret);
  EXPECT_EQ(*stored(h).output->ret, (pt::FunctionReturn{.id = id, .typeName = "I32"}));
  EXPECT_EQ(function.ret(), nullptr) << "the item waits for the queued sync";
  flushQueued();
  ASSERT_NE(function.ret(), nullptr);
  EXPECT_EQ(function.ret()->id(), id);
  EXPECT_NO_THROW(Interaction::terminalOf(*function.ret(), false, 0));
}

TEST(TestFunction, CanDeleteParameterAndUndo) {
  Interaction h("interaction/wired_function.fl");
  auto& function = h.find<diagram::Function>(1);

  pickAt(h, h.aim(h.find<diagram::Parameter>(2)), "Delete");

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_EQ(function.parameters().size(), 1U) << "the item waits for the queued sync";
  flushQueued();
  EXPECT_TRUE(function.parameters().empty());
  EXPECT_EQ(testutil::all<diagram::Conduit>(h.scene()).size(), 1U);
  h.stack().undo();
  flushQueued();
  EXPECT_EQ(function.parameters().size(), 1U);
  EXPECT_TRUE(testutil::routed(h.find<diagram::Conduit>(6)));
}

TEST(TestFunction, CanDeleteReturnAndUndo) {
  Interaction h("interaction/wired_function.fl");
  auto& function = h.find<diagram::Function>(1);

  pickAt(h, h.aim(h.find<diagram::Return>(9)), "Delete");

  EXPECT_EQ(h.stack().count(), 1);
  EXPECT_NE(function.ret(), nullptr) << "the item waits for the queued sync";
  flushQueued();
  EXPECT_EQ(function.ret(), nullptr);
  EXPECT_EQ(testutil::all<diagram::Conduit>(h.scene()).size(), 1U);
  h.stack().undo();
  flushQueued();
  EXPECT_NE(function.ret(), nullptr);
  EXPECT_TRUE(testutil::routed(h.find<diagram::Conduit>(7)));
}

class TestFunctionOnEachFixture : public testing::TestWithParam<std::filesystem::path> { };

TEST_P(TestFunctionOnEachFixture, ShowsItsData) {
  Interaction h(GetParam().string());

  for (const auto* function : testutil::all<diagram::Function>(h.scene())) {
    const auto& signature = function->signature();
    ASSERT_EQ(Interaction::directChildren<shape::LineEdit>(*function).size(), 1U) << function->id();
    EXPECT_EQ(shown(nameOf(*function)), signature.name);
    for (const diagram::Parameter* item : function->parameters()) {
      const auto& params = signature.input->parameters;
      const auto param = std::ranges::find(params, item->id(), &pt::FunctionParameter::id);
      ASSERT_NE(param, params.end());
      ASSERT_EQ(Interaction::directChildren<shape::LineEdit>(*item).size(), 1U) << item->id();
      ASSERT_EQ(Interaction::directChildren<shape::Choice>(*item).size(), 1U) << item->id();
      EXPECT_EQ(shown(nameOf(*item)), param->name);
      EXPECT_EQ(typeOf(*item).text().toStdString(), param->typeName);
    }
    if (const diagram::Return* ret = function->ret()) {
      ASSERT_EQ(Interaction::directChildren<shape::Choice>(*ret).size(), 1U) << ret->id();
      EXPECT_EQ(typeOf(*ret).text().toStdString(), signature.output->ret->typeName);
    }
  }
}

INSTANTIATE_TEST_SUITE_P(Fixtures,
                         TestFunctionOnEachFixture,
                         testing::ValuesIn(testutil::readWriteFixtures(true)),
                         testutil::fixtureName);
