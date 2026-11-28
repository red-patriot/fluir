#include "editor/diagram/field_text.hpp"

#include <gtest/gtest.h>

#include "editor/core/field.hpp"
#include "editor/diagram/function.hpp"
#include "interaction.hpp"

namespace {

  namespace diagram = fluir::editor::diagram;
  using fluir::editor::Field;
  using testutil::Interaction;

}  // namespace

TEST(FieldText, AFunctionNameRenames) {
  Interaction h("read/simple_binary_expr.fl");
  auto& function = h.find<diagram::Function>(1);

  h.typeInto(Interaction::fieldOf<diagram::FieldText>(function, {Field::Kind::Name}), "renamed");
  h.key(Qt::Key_Return);

  EXPECT_EQ(function.text({Field::Kind::Name}), "renamed");
  EXPECT_EQ(h.scene().selectedItems(), QList<QGraphicsItem*>{&function});
}

TEST(FieldText, AParameterNameRenames) {
  Interaction h("read/function_with_input_only.fl");
  auto& function = h.find<diagram::Function>(1);
  const Field name{Field::Kind::ParamName, 0};

  h.typeInto(Interaction::fieldOf<diagram::FieldText>(function, name), "x");
  h.key(Qt::Key_Return);

  EXPECT_EQ(function.text(name), "x");
}
