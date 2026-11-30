#include <QFontMetricsF>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/scene/item_style.hpp"
#include "editor/view/draw/call.hpp"
#include "editor/view/draw/function.hpp"

using fluir::editor::EditorContext;
using fluir::editor::Rect;

namespace {
  const EditorContext CTX;
  const Rect RECT{10, 20, 120, 90};

  bool inside(const Rect& inner, const Rect& outer) {
    return inner.x >= outer.x && inner.y >= outer.y && inner.x + inner.w <= outer.x + outer.w &&
           inner.y + inner.h <= outer.y + outer.h;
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

TEST(TestLabels, FunctionNameSitsInTheHeaderBand) {
  const Rect name = fluir::editor::draw::nameRect(makeFunction(), RECT, CTX.layout);

  EXPECT_TRUE(inside(name, Rect{RECT.x, RECT.y, RECT.w, CTX.layout.headerH()}));
  EXPECT_GT(name.w, 0);
}

TEST(TestLabels, ParameterTypeSitsBeforeItsName) {
  const auto [type, name] = fluir::editor::draw::paramLabels(makeFunction(), 20, RECT, CTX.layout);

  EXPECT_TRUE(inside(type, RECT));
  EXPECT_TRUE(inside(name, RECT));
  EXPECT_GT(name.w, 0);
  EXPECT_LE(type.x + type.w, name.x);
}

TEST(TestLabels, ReturnTypeSitsInsideTheReturn) {
  const Rect type = fluir::editor::draw::returnTypeRect(makeFunction(), 25, RECT, CTX.layout);

  EXPECT_TRUE(inside(type, RECT));
  EXPECT_GT(type.w, 0);
}

TEST(TestLabels, ATypeTagIsWideEnoughForItsWholeText) {
  const fluir::editor::draw::Signature fn = makeFunction();
  const double needed =
    QFontMetricsF(fluir::editor::style::tagFont()).horizontalAdvance("I32") + 2 * CTX.layout.textPad;

  EXPECT_GE(fluir::editor::draw::paramLabels(fn, 20, RECT, CTX.layout).type.w, needed);
  EXPECT_GE(fluir::editor::draw::returnTypeRect(fn, 25, RECT, CTX.layout).w, needed);
}
