#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/operator.hpp"
#include "editor/core/field.hpp"
#include "editor/core/literal_text.hpp"
#include "editor/diagram/binary.hpp"
#include "editor/diagram/call.hpp"
#include "editor/diagram/comment.hpp"
#include "editor/diagram/constant.hpp"
#include "editor/diagram/export.hpp"
#include "editor/diagram/field_text.hpp"
#include "editor/diagram/field_view.hpp"
#include "editor/diagram/toggle.hpp"
#include "editor/diagram/unary.hpp"
#include "editor/view/draw/call.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace draw = fluir::editor::draw;
namespace pt = fluir::pt;
using fluir::editor::Field;
using testutil::Interaction;

namespace {
  const Field LITERAL{.kind = Field::Kind::Literal};
  const Field BOOL{.kind = Field::Kind::Bool};
  const Field TEXT{.kind = Field::Kind::Text};
  const Field OPERATOR{.kind = Field::Kind::Operator};
  const Field TARGET{.kind = Field::Kind::Target};

  const fluir::FlowGraphLocation LOCATION{.x = 40, .y = 33, .z = 7, .width = 14, .height = 9};
}  // namespace

TEST(Show, ConstantShowsItsNewValueAndLocation) {
  Interaction h("read/int_constants.fl");
  auto& constant = h.find<diagram::Constant>(3);
  pt::Constant next = constant.data();
  next.value = "999";
  next.location = LOCATION;
  const auto unit = h.unit();

  constant.show(next);

  EXPECT_EQ(constant.data(), next);
  EXPECT_EQ(constant.pos(), QPointF(LOCATION.x * unit, LOCATION.y * unit));
  EXPECT_EQ(constant.zValue(), LOCATION.z);
  EXPECT_EQ(constant.boundingRect().size(), QSizeF(LOCATION.width * unit, LOCATION.height * unit));
  EXPECT_EQ(Interaction::fieldOf<diagram::FieldText>(constant, LITERAL).toPlainText().toStdString(),
            fluir::editor::renderLiteral(next));
  EXPECT_EQ(&h.find<diagram::Constant>(3), &constant);
}

TEST(Show, ABoolConstantShowsItsToggledValue) {
  Interaction h("read/read_boolean.fl");
  auto& constant = h.find<diagram::Constant>(1);
  auto& toggle = Interaction::fieldOf<diagram::Toggle>(constant, BOOL);
  ASSERT_FALSE(toggle.value());
  pt::Constant next = constant.data();
  next.value = "true";

  constant.show(next);

  EXPECT_TRUE(toggle.value());
}

TEST(Show, CommentShowsItsNewText) {
  Interaction h("read/top_level_comment_only.fl");
  auto& comment = h.find<diagram::Comment>(1);
  pt::Comment next = comment.data();
  next.text = "goodbye";
  next.location = LOCATION;
  const auto unit = h.unit();

  comment.show(next);

  EXPECT_EQ(comment.data(), next);
  EXPECT_EQ(comment.pos(), QPointF(LOCATION.x * unit, LOCATION.y * unit));
  EXPECT_EQ(comment.zValue(), LOCATION.z);
  EXPECT_EQ(comment.boundingRect().size(), QSizeF(LOCATION.width * unit, LOCATION.height * unit));
  EXPECT_EQ(Interaction::fieldOf<diagram::FieldText>(comment, TEXT).toPlainText().toStdString(), "goodbye");
}

TEST(Show, BinaryShowsItsNewOperator) {
  Interaction h("read/simple_binary_expr.fl");
  auto& binary = h.find<diagram::Binary>(1);
  pt::Binary next = binary.data();
  next.op = fluir::Operator::STAR;
  next.location = LOCATION;
  const auto unit = h.unit();

  binary.show(next);

  EXPECT_EQ(binary.data(), next);
  EXPECT_EQ(binary.pos(), QPointF(LOCATION.x * unit, LOCATION.y * unit));
  EXPECT_EQ(binary.zValue(), LOCATION.z);
  EXPECT_EQ(binary.boundingRect().size(), QSizeF(LOCATION.width * unit, LOCATION.height * unit));
  EXPECT_EQ(Interaction::fieldOf<diagram::FieldView>(binary, OPERATOR).text().toStdString(),
            std::string(fluir::stringify(fluir::Operator::STAR)));
}

TEST(Show, UnaryShowsItsNewOperator) {
  Interaction h("read/simple_unary_expr.fl");
  auto& unary = h.find<diagram::Unary>(7);
  pt::Unary next = unary.data();
  next.op = fluir::Operator::BANG;
  next.location = LOCATION;
  const auto unit = h.unit();

  unary.show(next);

  EXPECT_EQ(unary.data(), next);
  EXPECT_EQ(unary.pos(), QPointF(LOCATION.x * unit, LOCATION.y * unit));
  EXPECT_EQ(unary.zValue(), LOCATION.z);
  EXPECT_EQ(unary.boundingRect().size(), QSizeF(LOCATION.width * unit, LOCATION.height * unit));
  EXPECT_EQ(Interaction::fieldOf<diagram::FieldView>(unary, OPERATOR).text().toStdString(),
            std::string(fluir::stringify(fluir::Operator::BANG)));
}

TEST(Show, CallShowsItsNewTargetAndArgumentName) {
  Interaction h("read/function_call.fl");
  auto& call = h.find<diagram::Call>(3);
  pt::Call next = call.data();
  next.target = "sub";
  next.arguments.at(0).name = "left";
  next.location = LOCATION;
  const auto unit = h.unit();

  call.show(next);

  EXPECT_EQ(call.data(), next);
  EXPECT_EQ(call.pos(), QPointF(LOCATION.x * unit, LOCATION.y * unit));
  EXPECT_EQ(call.zValue(), LOCATION.z);
  EXPECT_EQ(call.boundingRect().size(), QSizeF(LOCATION.width * unit, LOCATION.height * unit));
  EXPECT_EQ(Interaction::fieldOf<diagram::FieldText>(call, TARGET).toPlainText().toStdString(), "sub");
  EXPECT_EQ(Interaction::fieldOf<diagram::FieldText>(call, {Field::Kind::Arg, 0}).toPlainText().toStdString(), "left");
}

TEST(Show, ShowMovesTerminalsWithTheNode) {
  Interaction h("read/function_call.fl");
  auto& call = h.find<diagram::Call>(3);
  pt::Call next = call.data();
  next.location.width += 10;

  call.show(next);

  const fluir::editor::Rect frame{0, 0, next.location.width * h.unit(), next.location.height * h.unit()};
  const auto anchors = draw::anchors(next, frame, h.ctx().layout);
  const auto& output = Interaction::terminalOf(call, true, 0);
  EXPECT_EQ(output.pos(), QPointF(anchors.outputs.at(0).x, anchors.outputs.at(0).y));
}

TEST(Show, TheSceneExportsTheNewData) {
  Interaction h("read/simple_binary_expr.fl");
  auto& binary = h.find<diagram::Binary>(1);
  pt::Binary next = binary.data();
  next.op = fluir::Operator::SLASH;
  next.location = LOCATION;

  binary.show(next);

  const pt::ParseTree tree = h.tree();
  const auto& function = std::get<pt::FunctionDecl>(tree.declarations.at(1));
  EXPECT_EQ(std::get<pt::Binary>(function.body.nodes.at(1)), next);
}
