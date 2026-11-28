#include <algorithm>
#include <QFontMetricsF>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/core/field.hpp"
#include "editor/scene/item_style.hpp"
#include "editor/view/draw/call.hpp"
#include "editor/view/draw/conditional.hpp"
#include "editor/view/draw/function.hpp"

using fluir::editor::EditorContext;
using fluir::editor::Field;
using fluir::editor::FieldLabel;
using fluir::editor::Rect;
using Kind = fluir::editor::Field::Kind;

namespace {
  const EditorContext CTX;
  const Rect RECT{10, 20, 120, 90};

  std::vector<Field> fieldsOf(const std::vector<FieldLabel>& labels) {
    std::vector<Field> out;
    for (const FieldLabel& label : labels) {
      out.push_back(label.field);
    }
    return out;
  }

  bool inside(const Rect& inner, const Rect& outer) {
    return inner.x >= outer.x && inner.y >= outer.y && inner.x + inner.w <= outer.x + outer.w &&
           inner.y + inner.h <= outer.y + outer.h;
  }

  void expectAllInside(const std::vector<FieldLabel>& labels, const Rect& outer) {
    for (const FieldLabel& label : labels) {
      EXPECT_TRUE(inside(label.rect, outer)) << "field kind " << static_cast<int>(label.field.kind);
    }
  }

  const FieldLabel& labelFor(const std::vector<FieldLabel>& labels, Field field) {
    const auto it = std::ranges::find(labels, field, &FieldLabel::field);
    EXPECT_NE(it, labels.end());
    return *it;
  }

  fluir::editor::draw::Signature makeFunction() {
    return {.name = "main",
            .input = fluir::pt::FunctionInputBlock{.parameters = {{.id = 19, .name = "w", .typeName = "I32"},
                                                                  {.id = 20, .name = "x", .typeName = "I32"}}},
            .output = fluir::pt::FunctionOutputBlock{.ret = fluir::pt::FunctionReturn{.id = 25, .typeName = "I32"}}};
  }
}  // namespace

TEST(TestLabels, CallRowsStackBelowTheHeaderInsideTheNode) {
  const Rect header = fluir::editor::draw::headerRect(RECT, CTX.layout);
  const Rect first = fluir::editor::draw::callRowRect(RECT, 0, CTX.layout);
  const Rect second = fluir::editor::draw::callRowRect(RECT, 1, CTX.layout);

  for (const Rect& row : {header, first, second}) {
    EXPECT_TRUE(inside(row, RECT));
    EXPECT_GT(row.h, 0);
  }
  EXPECT_EQ(header.y, RECT.y);
  EXPECT_LE(header.y + header.h, first.y);
  EXPECT_LE(first.y + first.h, second.y);
}

TEST(TestLabels, ConditionalHasNoLabels) {
  const fluir::editor::draw::Ports conditional{};

  EXPECT_TRUE(fluir::editor::draw::labels(conditional, RECT, CTX.layout).empty());
}

TEST(TestLabels, FunctionFrameLabelsItsNameInTheHeaderBand) {
  const fluir::editor::draw::Signature fn = makeFunction();
  const auto labels = fluir::editor::draw::labels(fn, RECT, CTX.layout);

  EXPECT_EQ(fieldsOf(labels), std::vector<Field>{{Kind::Name}});
  expectAllInside(labels, Rect{RECT.x, RECT.y, RECT.w, CTX.layout.headerH()});
}

TEST(TestLabels, ParameterLabelsItsTypeAndNameByItsPosition) {
  const fluir::editor::draw::Signature fn = makeFunction();
  const auto labels = fluir::editor::draw::labels(fn, 20, RECT, CTX.layout);

  ASSERT_EQ(fieldsOf(labels), (std::vector<Field>{{Kind::ParamType, 1}, {Kind::ParamName, 1}}));
  expectAllInside(labels, RECT);
  const Rect type = labelFor(labels, {Kind::ParamType, 1}).rect;
  const Rect name = labelFor(labels, {Kind::ParamName, 1}).rect;
  EXPECT_LE(type.x + type.w, name.x) << "the type tag sits before the name";
}

TEST(TestLabels, ReturnLabelsItsType) {
  const auto labels = fluir::editor::draw::labels(makeFunction(), 25, RECT, CTX.layout);

  EXPECT_EQ(fieldsOf(labels), std::vector<Field>{{Kind::ReturnType}});
  expectAllInside(labels, RECT);
}

TEST(TestLabels, ATypeIsATagAndEveryOtherFieldIsText) {
  using fluir::editor::FieldLook;
  const fluir::editor::draw::Signature fn = makeFunction();
  const auto parameter = fluir::editor::draw::labels(fn, 20, RECT, CTX.layout);
  const auto ret = fluir::editor::draw::labels(fn, 25, RECT, CTX.layout);
  const auto header = fluir::editor::draw::labels(fn, RECT, CTX.layout);
  ASSERT_EQ(parameter.size(), 2U);
  ASSERT_EQ(ret.size(), 1U);

  EXPECT_EQ(labelFor(parameter, {Kind::ParamType, 1}).look, FieldLook::Tag);
  EXPECT_EQ(labelFor(parameter, {Kind::ParamName, 1}).look, FieldLook::Text);
  EXPECT_EQ(labelFor(ret, {Kind::ReturnType}).look, FieldLook::Tag);
  EXPECT_EQ(labelFor(header, {Kind::Name}).look, FieldLook::Text);
}

TEST(TestLabels, ATypeTagIsWideEnoughForItsWholeText) {
  const fluir::editor::draw::Signature fn = makeFunction();
  const auto parameter = fluir::editor::draw::labels(fn, 20, RECT, CTX.layout);
  const auto ret = fluir::editor::draw::labels(fn, 25, RECT, CTX.layout);
  const double needed =
    QFontMetricsF(fluir::editor::style::tagFont()).horizontalAdvance("I32") + 2 * CTX.layout.textPad;

  EXPECT_GE(labelFor(parameter, {Kind::ParamType, 1}).rect.w, needed);
  EXPECT_GE(labelFor(ret, {Kind::ReturnType}).rect.w, needed);
}
