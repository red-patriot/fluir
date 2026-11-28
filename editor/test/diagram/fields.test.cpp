#include <filesystem>
#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/core/field.hpp"
#include "editor/diagram/field_text.hpp"
#include "editor/diagram/field_view.hpp"
#include "editor/diagram/function.hpp"
#include "interaction.hpp"

namespace fs = std::filesystem;
namespace diagram = fluir::editor::diagram;
namespace pt = fluir::pt;
using fluir::editor::Field;
using testutil::Interaction;

namespace {
  pt::FunctionDecl& functionOf(pt::ParseTree& tree, fluir::ID id) {
    return std::get<pt::FunctionDecl>(tree.declarations.at(id));
  }

}  // namespace

class FieldsOnEachFixture : public testing::TestWithParam<fs::path> { };

INSTANTIATE_TEST_SUITE_P(Fixtures,
                         FieldsOnEachFixture,
                         testing::ValuesIn(testutil::readWriteFixtures(true)),
                         testutil::fixtureName);

TEST_P(FieldsOnEachFixture, EveryFieldPartShowsItsNodesText) {
  Interaction h(GetParam().string());

  for (const diagram::FieldText* part : testutil::all<diagram::FieldText>(h.scene())) {
    EXPECT_EQ(part->toPlainText().toStdString(), part->node().text(part->field())) << "node " << part->node().id();
  }
  for (const diagram::FieldView* part : testutil::all<diagram::FieldView>(h.scene())) {
    EXPECT_EQ(part->text().toStdString(), part->node().text(part->field())) << "node " << part->node().id();
  }
}

TEST(Fields, AFunctionNameIsAnIdentifier) {
  Interaction h("read/simple_binary_expr.fl");
  auto& function = h.find<diagram::Function>(1);
  pt::ParseTree expected = h.tree();
  functionOf(expected, 1).name = "renamed";

  EXPECT_EQ(function.text({Field::Kind::Name}), "foo");
  EXPECT_FALSE(function.setText({Field::Kind::Name}, "1bad"));
  EXPECT_FALSE(function.setText({Field::Kind::Name}, ""));
  ASSERT_TRUE(function.setText({Field::Kind::Name}, "renamed"));

  EXPECT_EQ(h.tree(), expected);
  EXPECT_EQ(Interaction::fieldOf<diagram::FieldText>(function, {Field::Kind::Name}).toPlainText(), "renamed");
}

TEST(Fields, AParameterNameIsAnIdentifier) {
  Interaction h("read/function_with_input_only.fl");
  auto& function = h.find<diagram::Function>(1);
  const Field name{Field::Kind::ParamName, 1};
  pt::ParseTree expected = h.tree();
  functionOf(expected, 1).input->parameters[1].name = "c";

  EXPECT_EQ(function.text(name), "b");
  EXPECT_FALSE(function.setText(name, "not valid"));
  ASSERT_TRUE(function.setText(name, "c"));

  EXPECT_EQ(h.tree(), expected);
  EXPECT_EQ(Interaction::fieldOf<diagram::FieldText>(function, name).toPlainText(), "c");
}

TEST(Fields, AParameterTypeIsABuiltinType) {
  Interaction h("read/function_with_input_only.fl");
  auto& function = h.find<diagram::Function>(1);
  const Field type{Field::Kind::ParamType, 0};
  pt::ParseTree expected = h.tree();
  functionOf(expected, 1).input->parameters[0].typeName = "F64";

  EXPECT_EQ(function.text(type), "I32");
  EXPECT_FALSE(function.setText(type, "Widget"));
  ASSERT_TRUE(function.setText(type, "F64"));

  EXPECT_EQ(h.tree(), expected);
  EXPECT_EQ(Interaction::fieldOf<diagram::FieldView>(function, type).text(), "F64");
}

TEST(Fields, AReturnTypeIsABuiltinType) {
  Interaction h("read/function_with_output_only.fl");
  auto& function = h.find<diagram::Function>(1);
  const Field type{Field::Kind::ReturnType};
  pt::ParseTree expected = h.tree();
  functionOf(expected, 1).output->ret->typeName = "I8";

  EXPECT_EQ(function.text(type), "F64");
  EXPECT_FALSE(function.setText(type, "f64"));
  ASSERT_TRUE(function.setText(type, "I8"));

  EXPECT_EQ(h.tree(), expected);
}
