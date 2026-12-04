#ifndef FLUIR_EDITOR_TEST_DIAGRAM_SHAPE_SHAPE_HARNESS_HPP
#define FLUIR_EDITOR_TEST_DIAGRAM_SHAPE_SHAPE_HARNESS_HPP

#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QMenu>
#include <QTest>
#include <utility>

#include <gtest/gtest.h>

#include "editor/core/editor_context.hpp"
#include "editor/core/geometry.hpp"
#include "editor/scene/graph_view.hpp"
#include "interaction.hpp"

namespace testutil {

  /** A value behind fake hooks, counting what a shape does with them. */
  template <class T>
  struct Fake {
    T value{};
    int sets = 0;
    int clicks = 0;
    bool applies = true;  // false: a set lands later, as a queued sync does

    /** The members every shape's hooks share, as hooks of type `H`. */
    template <class H>
    H hooks() {
      H out;
      out.get = [this] { return value; };
      out.set = [this](T next) {
        ++sets;
        if (applies) {
          value = std::move(next);
        }
      };
      out.onClick = [this] { ++clicks; };
      return out;
    }
  };

  /** A shown view at zoom 1 over one parent item for a shape under test. */
  class ShapeHarness {
   public:
    static constexpr fluir::editor::Rect kPlaced{.x = 20, .y = 20, .w = 120, .h = 40};

    ShapeHarness() : view_(ctx_) {
      scene_.addItem(&parent_);
      view_.setScene(&scene_);
      view_.resize(400, 300);
      view_.show();
      view_.activateWindow();
      EXPECT_TRUE(QTest::qWaitForWindowActive(&view_));
      view_.resetTransform();
      view_.centerOn(parent_.rect().center());
    }

    ~ShapeHarness() {
      if (QMenu* menu = Interaction::popup()) {
        menu->close();
      }
      // Shapes still holding focus must not commit into fakes that are going away.
      for (QGraphicsItem* child : parent_.childItems()) {
        child->hide();
      }
      scene_.removeItem(&parent_);
    }

    ShapeHarness(const ShapeHarness&) = delete;
    ShapeHarness& operator=(const ShapeHarness&) = delete;

    const fluir::editor::EditorContext& ctx() const { return ctx_; }
    QGraphicsItem& parent() { return parent_; }
    fluir::editor::GraphView& view() { return view_; }

    QPoint aim(const QGraphicsItem& item) { return view_.mapFromScene(item.mapToScene(item.boundingRect().center())); }
    void click(QPoint at, Qt::MouseButton button = Qt::LeftButton) {
      QTest::mouseClick(view_.viewport(), button, {}, at);
    }
    /** Clicks empty canvas, taking focus from any shape. */
    void clickAway() { click(view_.mapFromScene(QPointF(190, 90))); }
    void key(Qt::Key key, Qt::KeyboardModifiers modifiers = {}) { QTest::keyClick(&view_, key, modifiers); }
    void type(const QString& text) { QTest::keyClicks(&view_, text); }
    /** Opens `field` with a click, then replaces its text by typing `text` (no Enter). */
    void typeInto(const QGraphicsItem& field, const QString& text) {
      click(aim(field));
      key(Qt::Key_A, Qt::ControlModifier);
      type(text);
    }

   private:
    fluir::editor::EditorContext ctx_;
    QGraphicsScene scene_;
    QGraphicsRectItem parent_{0, 0, 200, 100};
    fluir::editor::GraphView view_;
  };

}  // namespace testutil

#endif
