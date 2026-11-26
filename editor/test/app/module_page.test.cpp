#include "editor/app/module_page.hpp"

#include <algorithm>
#include <filesystem>
#include <optional>
#include <QAction>
#include <QKeySequence>
#include <QPointer>
#include <QSignalSpy>
#include <QUndoCommand>
#include <QUndoStack>
#include <stdexcept>
#include <string>
#include <utility>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/commands/delete_node.hpp"
#include "editor/commands/set_comment_text.hpp"
#include "editor/core/editor_context.hpp"
#include "editor/diagram/comment.hpp"
#include "editor/diagram/export.hpp"
#include "editor/diagram/node.hpp"
#include "editor/document/tree_path.hpp"
#include "editor/scene/graph_view.hpp"
#include "editor/scene/module_scene.hpp"
#include "fixture_loader.hpp"
#include "interaction.hpp"

namespace fs = std::filesystem;
using fluir::editor::ModulePage;

namespace {
  const fs::path INT_CONSTANTS = fs::path(TEST_FOLDER) / "read" / "int_constants.fl";
  const fs::path TOP_COMMENT = fs::path(TEST_FOLDER) / "read" / "top_level_comment_only.fl";

  fluir::pt::ParseTree load(const fs::path& program) {
    testutil::Loaded loaded = testutil::loadFixture(program.string());
    EXPECT_TRUE(loaded.result.tree.has_value());
    return std::move(loaded.result.tree).value_or(fluir::pt::ParseTree{});
  }

  fs::path scratchCopy(const fs::path& fixture, const std::string& name) {
    const fs::path out = fs::temp_directory_path() / ("fluir_page_test_" + name + ".fl");
    fs::copy_file(fixture, out, fs::copy_options::overwrite_existing);
    return out;
  }

  // Counts its runs; stands in for an edit until the commands land.
  struct CountingCommand : QUndoCommand {
    int* runs;

    explicit CountingCommand(int* r) : runs(r) { }

    void redo() override { ++*runs; }
    void undo() override { --*runs; }
  };

  fluir::editor::ModuleScene* sceneOf(const ModulePage& page) {
    return dynamic_cast<fluir::editor::ModuleScene*>(page.findChild<fluir::editor::GraphView*>()->scene());
  }

  struct Harness {
    fluir::editor::EditorContext ctx;
    ModulePage page;

    Harness(std::optional<fs::path> program, const fluir::pt::ParseTree& tree) : page(ctx, std::move(program), tree) { }

    explicit Harness(const fs::path& program) : Harness(program, load(program)) { }

    QAction* action(const char* name) {
      auto* found = page.findChild<QAction*>(name);
      EXPECT_NE(found, nullptr) << name;
      return found;
    }
  };

  std::string docComment(const ModulePage& page) {
    const auto* comment = fluir::editor::elementAt<fluir::pt::Comment>(page.document().tree(), {1});
    return comment ? comment->text : "<missing>";
  }

  std::string commentText(const ModulePage& page) {
    for (QGraphicsItem* item : sceneOf(page)->items()) {
      if (const auto* comment = dynamic_cast<fluir::editor::diagram::Comment*>(item)) {
        return comment->data().text;
      }
    }
    return "<missing>";
  }

  void setComment(ModulePage& page, std::string text) {
    page.document().push(std::make_unique<fluir::editor::SetCommentText>(fluir::FullID{1}, std::move(text)));
  }
}  // namespace

TEST(ModulePage, ActionsCarryTheStandardShortcuts) {
  Harness h(INT_CONSTANTS);

  EXPECT_EQ(h.action("save")->shortcut(), QKeySequence(QKeySequence::Save));
  EXPECT_EQ(h.action("saveAs")->shortcut(), QKeySequence(QKeySequence::SaveAs));
  EXPECT_EQ(h.action("undo")->shortcut(), QKeySequence(QKeySequence::Undo));
  EXPECT_EQ(h.action("redo")->shortcut(), QKeySequence(QKeySequence::Redo));
}

TEST(ModulePage, UndoAndRedoKeepTheirNames) {
  Harness h(INT_CONSTANTS);
  int runs = 0;

  h.page.undoStack().push(new CountingCommand(&runs));
  EXPECT_EQ(h.action("undo")->text(), "Undo");
  h.action("undo")->trigger();
  EXPECT_EQ(h.action("redo")->text(), "Redo");
}

TEST(ModulePage, UndoAndRedoFollowTheStack) {
  Harness h(INT_CONSTANTS);
  int runs = 0;
  EXPECT_FALSE(h.action("undo")->isEnabled());
  EXPECT_FALSE(h.action("redo")->isEnabled());

  h.page.undoStack().push(new CountingCommand(&runs));
  ASSERT_TRUE(h.action("undo")->isEnabled());
  EXPECT_FALSE(h.action("redo")->isEnabled());

  h.action("undo")->trigger();
  EXPECT_EQ(runs, 0);
  EXPECT_FALSE(h.action("undo")->isEnabled());
  ASSERT_TRUE(h.action("redo")->isEnabled());

  h.action("redo")->trigger();
  EXPECT_EQ(runs, 1);
}

TEST(ModulePage, ShowsItsSceneInTheView) {
  Harness h(INT_CONSTANTS);

  const auto* view = h.page.findChild<fluir::editor::GraphView*>();
  ASSERT_NE(view, nullptr);
  EXPECT_NE(dynamic_cast<fluir::editor::ModuleScene*>(view->scene()), nullptr);
}

TEST(ModulePage, OwnsItsScene) {
  const fluir::editor::EditorContext ctx;
  auto* page = new ModulePage(ctx, std::nullopt, fluir::pt::ParseTree{});
  const QPointer<QObject> scene = page->findChild<fluir::editor::GraphView*>()->scene();
  ASSERT_NE(scene, nullptr);

  delete page;

  EXPECT_EQ(scene, nullptr);
}

TEST(ModulePage, ItsSceneEditsGoOnItsStack) {
  Harness h(INT_CONSTANTS);

  auto* scene = sceneOf(h.page);
  ASSERT_NE(scene, nullptr);
  EXPECT_EQ(&scene->undoStack(), &h.page.undoStack());
}

// TODO: Refactor harness later
TEST(ModulePage, DocumentHoldsTheLoadedTree) {
  Harness h(INT_CONSTANTS);

  EXPECT_EQ(h.page.document().tree(), load(INT_CONSTANTS));
}

TEST(ModulePage, SceneReadsTheDocumentTree) {
  Harness h(INT_CONSTANTS);

  auto* scene = sceneOf(h.page);
  ASSERT_NE(scene, nullptr);
  EXPECT_EQ(&scene->tree(), &h.page.document().tree());
}

TEST(ModulePage, ALegacyEditUpdatesTheDocument) {
  Harness h(INT_CONSTANTS);
  auto* scene = sceneOf(h.page);
  ASSERT_NE(scene, nullptr);
  const auto loaded = load(INT_CONSTANTS);
  const auto items = scene->items();
  const auto it = std::ranges::find_if(
    items, [](const QGraphicsItem* i) { return dynamic_cast<const fluir::editor::diagram::FluirNode*>(i); });
  ASSERT_NE(it, items.end());

  h.page.undoStack().push(new fluir::editor::DeleteNode(*dynamic_cast<fluir::editor::diagram::FluirNode*>(*it)));

  EXPECT_EQ(h.page.document().tree(), fluir::editor::diagram::exportTree(*scene));
  EXPECT_NE(h.page.document().tree(), loaded);
}

TEST(ModulePage, UndoingALegacyEditRestoresTheDocument) {
  Harness h(INT_CONSTANTS);
  auto* scene = sceneOf(h.page);
  ASSERT_NE(scene, nullptr);
  const auto items = scene->items();
  const auto it = std::ranges::find_if(
    items, [](const QGraphicsItem* i) { return dynamic_cast<const fluir::editor::diagram::FluirNode*>(i); });
  ASSERT_NE(it, items.end());
  h.page.undoStack().push(new fluir::editor::DeleteNode(*dynamic_cast<fluir::editor::diagram::FluirNode*>(*it)));

  h.page.undoStack().undo();

  EXPECT_EQ(h.page.document().tree(), load(INT_CONSTANTS));
}

TEST(ModulePage, ADocEditStaysInTheDocument) {
  Harness h(TOP_COMMENT);

  setComment(h.page, "goodbye");
  testutil::flushQueued();

  EXPECT_EQ(docComment(h.page), "goodbye");
}

TEST(ModulePage, ADocEditReachesTheSceneOnceQueuedEventsRun) {
  Harness h(TOP_COMMENT);

  setComment(h.page, "goodbye");
  EXPECT_EQ(commentText(h.page), "hello");
  testutil::flushQueued();

  EXPECT_EQ(commentText(h.page), "goodbye");
}

TEST(ModulePage, UndoingADocEditRestoresTheScene) {
  Harness h(TOP_COMMENT);
  setComment(h.page, "goodbye");
  testutil::flushQueued();
  ASSERT_EQ(commentText(h.page), "goodbye");

  h.page.undoStack().undo();
  testutil::flushQueued();

  EXPECT_EQ(docComment(h.page), "hello");
  EXPECT_EQ(commentText(h.page), "hello");
}

TEST(ModulePage, AnInvalidDiagramThrows) {
  const fluir::editor::EditorContext ctx;
  const fluir::pt::ParseTree tree = load(fs::path(TEST_FOLDER) / "build_fails/dangling_sink.fl");

  EXPECT_THROW(ModulePage(ctx, std::nullopt, tree), std::invalid_argument);
}

TEST(ModulePage, SaveWritesTheModuleToTheProgram) {
  const fs::path program = scratchCopy(INT_CONSTANTS, "save");
  const fluir::pt::ParseTree tree = load(program);
  Harness h(program, tree);
  fs::resize_file(program, 0);

  h.action("save")->trigger();

  const testutil::Loaded reloaded = testutil::loadFixture(program.string());
  ASSERT_TRUE(reloaded.result.tree.has_value());
  EXPECT_EQ(*reloaded.result.tree, tree);
}

TEST(ModulePage, SaveMarksTheStackClean) {
  const fs::path program = scratchCopy(INT_CONSTANTS, "clean");
  Harness h(program);
  int runs = 0;
  h.page.undoStack().push(new CountingCommand(&runs));
  ASSERT_FALSE(h.page.undoStack().isClean());

  h.action("save")->trigger();

  EXPECT_TRUE(h.page.undoStack().isClean());
}

TEST(ModulePage, SaveAsAddsTheExtensionAndMovesTheProgram) {
  Harness h(std::nullopt, fluir::pt::ParseTree{});
  QSignalSpy moved(&h.page, &ModulePage::programChanged);
  const fs::path out = fs::temp_directory_path() / "fluir_page_test_save_as";
  const fs::path written = fs::path(out).replace_extension("fl");
  fs::remove(written);

  ASSERT_TRUE(h.page.saveAs(out));

  EXPECT_TRUE(fs::exists(written));
  EXPECT_EQ(h.page.program(), written);
  EXPECT_EQ(moved.count(), 1);
}

TEST(ModulePage, ExitRequestsClose) {
  Harness h(INT_CONSTANTS);
  QSignalSpy closes(&h.page, &ModulePage::closeRequested);

  h.action("exit")->trigger();

  EXPECT_EQ(closes.count(), 1);
}
