#ifndef FLUIR_EDITOR_TEST_INTERACTION_HPP
#define FLUIR_EDITOR_TEST_INTERACTION_HPP

#include <optional>
#include <QAction>
#include <QApplication>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QEvent>
#include <QGraphicsItem>
#include <QMenu>
#include <QMouseEvent>
#include <QPoint>
#include <QPointF>
#include <QString>
#include <QTest>
#include <QUndoStack>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"
#include "diagram_probe.hpp"
#include "editor/app/module_page.hpp"
#include "editor/core/editor_context.hpp"
#include "editor/core/field.hpp"
#include "editor/diagram/export.hpp"
#include "editor/diagram/move_grip.hpp"
#include "editor/diagram/node.hpp"
#include "editor/diagram/terminal.hpp"
#include "editor/document/module_document.hpp"
#include "editor/scene/graph_view.hpp"
#include "editor/scene/module_scene.hpp"
#include "fixture_loader.hpp"

namespace testutil {

  inline fluir::pt::ParseTree loadTree(const std::string& relPath) {
    Loaded loaded = loadFixture(relPath);
    EXPECT_TRUE(loaded.result.tree.has_value()) << relPath;
    return std::move(loaded.result.tree).value_or(fluir::pt::ParseTree{});
  }

  inline void flushQueued() { QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall); }

  /** A shown module page over a fixture at zoom 1, driven by mouse and keys through its view. */
  class Interaction {
   public:
    explicit Interaction(const std::string& fixture) : page_(ctx_, std::nullopt, loadTree(fixture)) {
      page_.resize(800, 600);
      page_.show();
      page_.activateWindow();
      EXPECT_TRUE(QTest::qWaitForWindowActive(&page_));
      view().resetTransform();
    }

    ~Interaction() {
      if (QMenu* menu = popup()) {
        menu->close();
      }
    }

    Interaction(const Interaction&) = delete;
    Interaction& operator=(const Interaction&) = delete;

    const fluir::editor::EditorContext& ctx() const { return ctx_; }
    double unit() const { return ctx_.layout.unitPx; }
    fluir::editor::GraphView& view() { return *page_.findChild<fluir::editor::GraphView*>(); }
    fluir::editor::ModuleScene& scene() {
      return *static_cast<fluir::editor::ModuleScene*>(page_.findChild<fluir::editor::GraphView*>()->scene());
    }
    QUndoStack& stack() { return page_.undoStack(); }
    fluir::editor::ModuleDocument& doc() { return page_.document(); }
    fluir::pt::ParseTree tree() { return fluir::editor::diagram::exportTree(scene()); }

    /** The one item of type `T` with `id`. */
    template <typename T>
    T& find(fluir::ID id) {
      std::vector<T*> found;
      for (T* item : all<T>(scene())) {
        if (item->id() == id) {
          found.push_back(item);
        }
      }
      if (found.size() != 1) {
        throw std::logic_error("expected one item with id " + std::to_string(id));
      }
      return *found.front();
    }

    /** The direct children of `item` of type `T`, in child order. */
    template <typename T>
    static std::vector<T*> directChildren(const QGraphicsItem& item) {
      std::vector<T*> found;
      for (QGraphicsItem* child : item.childItems()) {
        if (auto* t = dynamic_cast<T*>(child)) {
          found.push_back(t);
        }
      }
      return found;
    }

    /** Centers the view on scene point `target` and returns where it lands on the viewport. */
    QPoint aimAt(QPointF target) {
      view().centerOn(target);
      return view().mapFromScene(target);
    }

    /** Centers the view between scene points `a` and `b` and returns where each lands on the viewport. */
    std::pair<QPoint, QPoint> aimAt(QPointF a, QPointF b) {
      view().centerOn((a + b) / 2);
      return {view().mapFromScene(a), view().mapFromScene(b)};
    }

    /** Aims at the center of what `item` shows (its clip, if any), plus `offset` scene px. */
    QPoint aim(const QGraphicsItem& item, QPointF offset = {}) {
      const QPainterPath clip = item.clipPath();
      const QRectF shown = clip.isEmpty() ? item.boundingRect() : clip.boundingRect();
      return aimAt(item.mapToScene(shown.center()) + offset);
    }

    /** `node`'s one field part of type `T` for `field`, among all its descendants. */
    template <typename T>
    static T& fieldOf(const fluir::editor::diagram::FluirNode& node, fluir::editor::Field field) {
      const QList<QGraphicsItem*> top = node.childItems();
      std::vector<QGraphicsItem*> pending(top.begin(), top.end());
      std::vector<T*> found;
      while (!pending.empty()) {
        QGraphicsItem* item = pending.back();
        pending.pop_back();
        if (auto* part = dynamic_cast<T*>(item); part != nullptr && &part->node() == &node && part->field() == field) {
          found.push_back(part);
        }
        const QList<QGraphicsItem*> children = item->childItems();
        pending.insert(pending.end(), children.begin(), children.end());
      }
      if (found.size() != 1) {
        throw std::logic_error("expected one field part");
      }
      return *found.front();
    }

    /** `owner`'s terminal on the `output` side at `index`. */
    static fluir::editor::diagram::Terminal& terminalOf(const QGraphicsItem& owner, bool output, int index) {
      for (QGraphicsItem* child : owner.childItems()) {
        auto* terminal = dynamic_cast<fluir::editor::diagram::Terminal*>(child);
        if (terminal != nullptr && terminal->isOutput() == output && terminal->index() == index) {
          return *terminal;
        }
      }
      throw std::logic_error("no such terminal");
    }

    /** Drags from terminal `from` to terminal `to`. */
    void wire(const fluir::editor::diagram::Terminal& from, const fluir::editor::diagram::Terminal& to) {
      const auto [a, b] = aimAt(centerOf(&from), centerOf(&to));
      drag(a, b);
    }

    /** Selects `node` with a click on its move grip. */
    void select(const fluir::editor::diagram::FluirNode& node) {
      click(aim(*directChildren<fluir::editor::diagram::MoveGrip>(node).at(0)));
    }

    /** Opens `field` with a click, then replaces its text by typing `text` (no Enter). */
    void typeInto(const QGraphicsItem& field, const QString& text) {
      click(aim(field));
      QTest::keyClick(&view(), Qt::Key_A, Qt::ControlModifier);
      QTest::keyClicks(&view(), text);
    }

    /** Clicks `item` to open its menu, then picks `entry`. */
    void choose(const QGraphicsItem& item, const QString& entry) {
      click(aim(item));
      if (QMenu* menu = popup()) {
        for (QAction* action : menu->actions()) {
          if (action->text() == entry) {
            action->trigger();
            if (QMenu* open = popup()) {
              open->close();
            }
            return;
          }
        }
      }
      throw std::logic_error("no such menu entry");
    }

    /** The open popup menu, or null. */
    static QMenu* popup() { return qobject_cast<QMenu*>(QApplication::activePopupWidget()); }

    /** A point on `node`'s body clear of its terminals, grips and fields. */
    QPoint body(const QGraphicsItem& node) {
      const QRectF rect = node.sceneBoundingRect();
      return aim(node, QPointF(-rect.width() / 4, rect.height() / 2 - 2));
    }

    /** `point` moved by `units` grid units plus `extraPx` view px. */
    QPoint by(QPoint point, double xUnits, double yUnits, QPoint extraPx = {}) const {
      return point + QPoint(static_cast<int>(xUnits * unit()), static_cast<int>(yUnits * unit())) + extraPx;
    }

    void press(QPoint at) { QTest::mousePress(view().viewport(), Qt::LeftButton, {}, at); }
    void moveTo(QPoint at) { QTest::mouseMove(view().viewport(), at); }
    void release(QPoint at) { QTest::mouseRelease(view().viewport(), Qt::LeftButton, {}, at); }
    void click(QPoint at) {
      press(at);
      release(at);
    }
    /** A left release that leaves scene sync pending. */
    void releaseWithoutFlushing(QPoint at) {
      QMouseEvent event(
        QEvent::MouseButtonRelease, at, view().viewport()->mapToGlobal(at), Qt::LeftButton, Qt::NoButton, {});
      QApplication::sendEvent(view().viewport(), &event);
    }
    void drag(QPoint from, QPoint to) {
      press(from);
      moveTo(to);
      release(to);
    }
    void key(Qt::Key key, Qt::KeyboardModifiers modifiers = {}) { QTest::keyClick(&view(), key, modifiers); }

    /** Sends the context-menu request Qt makes from a right press at `at`. */
    void contextClick(QPoint at) {
      QContextMenuEvent event(QContextMenuEvent::Mouse, at, view().viewport()->mapToGlobal(at));
      QApplication::sendEvent(view().viewport(), &event);
    }

   private:
    fluir::editor::EditorContext ctx_;
    fluir::editor::ModulePage page_;
  };

}  // namespace testutil

#endif
