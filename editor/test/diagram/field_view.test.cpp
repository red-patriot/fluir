#include "editor/diagram/field_view.hpp"

#include <QAction>
#include <QMenu>
#include <QStringList>
#include <QTest>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "editor/core/choices.hpp"
#include "editor/core/field.hpp"
#include "editor/diagram/function.hpp"
#include "editor/scene/item_style.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
using fluir::editor::Field;
using testutil::Interaction;

namespace {
  QStringList entries(const QMenu& menu) {
    QStringList out;
    for (const QAction* action : menu.actions()) {
      out << action->text();
    }
    return out;
  }

  QStringList listOf(const std::vector<std::string>& options) {
    QStringList out;
    for (const std::string& option : options) {
      out << QString::fromStdString(option);
    }
    return out;
  }

  // Picks `entry` from the open menu.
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

TEST(FieldView, AParameterTypeOffersTheBuiltinTypes) {
  Interaction h("read/function_with_input_only.fl");
  auto& function = h.find<diagram::Function>(1);
  const Field type{Field::Kind::ParamType, 1};

  h.click(h.aim(Interaction::fieldOf<diagram::FieldView>(function, type)));
  ASSERT_NE(Interaction::popup(), nullptr);
  EXPECT_EQ(entries(*Interaction::popup()), listOf(fluir::editor::builtinTypes()));
  pick("U8");

  EXPECT_EQ(function.text(type), "U8");
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&function});
}

TEST(FieldView, AReturnTypeOffersTheBuiltinTypes) {
  Interaction h("read/function_with_output_only.fl");
  auto& function = h.find<diagram::Function>(1);

  h.click(h.aim(Interaction::fieldOf<diagram::FieldView>(function, {Field::Kind::ReturnType})));
  ASSERT_NE(Interaction::popup(), nullptr);
  EXPECT_EQ(entries(*Interaction::popup()), listOf(fluir::editor::builtinTypes()));
  pick("BOOL");

  EXPECT_EQ(function.text({Field::Kind::ReturnType}), "BOOL");
}

// TODO DM
TEST(FieldView, ATypeShowsInTheTagFont) {
  Interaction in("read/function_with_input_only.fl");
  Interaction out("read/function_with_output_only.fl");
  namespace style = fluir::editor::style;

  EXPECT_EQ(Interaction::fieldOf<diagram::FieldView>(in.find<diagram::Function>(1), {Field::Kind::ParamType, 0}).font(),
            style::tagFont());
  EXPECT_EQ(Interaction::fieldOf<diagram::FieldView>(out.find<diagram::Function>(1), {Field::Kind::ReturnType}).font(),
            style::tagFont());
}
