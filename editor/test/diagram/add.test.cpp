#include "editor/diagram/add.hpp"

#include <QGraphicsItem>
#include <stdexcept>
#include <type_traits>
#include <variant>

#include <gtest/gtest.h>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/core/intelligence.hpp"
#include "editor/core/scope_path.hpp"
#include "editor/diagram/conditional.hpp"
#include "editor/diagram/function.hpp"
#include "editor/diagram/node.hpp"
#include "editor/document/ids.hpp"
#include "editor/document/tree_path.hpp"
#include "interaction.hpp"

namespace diagram = fluir::editor::diagram;
namespace pt = fluir::pt;
using fluir::editor::blockAt;
using fluir::editor::nextId;
using fluir::editor::Vec2i;
using testutil::flushQueued;
using testutil::Interaction;

namespace {
  constexpr Vec2i POS{3, 4};

  pt::Block& bodyOf(pt::ParseTree& tree) { return std::get<pt::FunctionDecl>(tree.declarations.at(1)).body; }

  /** Sets the id and location of prototype to those of placed and returns prototype */
  template <typename Variant>
  Variant placedLike(Variant prototype, const Variant& placed) {
    std::visit(
      [&placed](auto& proto) {
        const auto& with = std::get<std::decay_t<decltype(proto)>>(placed);
        proto.id = with.id;
        proto.location = with.location;
      },
      prototype);
    return prototype;
  }

  template <typename Variant>
  fluir::FlowGraphLocation locationOf(const Variant& item) {
    return std::visit([](const auto& n) { return n.location; }, item);
  }

  diagram::FluirNode& childNode(const QGraphicsItem& scope, fluir::ID id) {
    for (QGraphicsItem* child : scope.childItems()) {
      if (auto* node = dynamic_cast<diagram::FluirNode*>(child); node != nullptr && node->id() == id) {
        return *node;
      }
    }
    throw std::logic_error("node not found");
  }

  diagram::FluirNode& topLevelNode(fluir::editor::ModuleScene& scene, fluir::ID id) {
    for (QGraphicsItem* item : scene.items()) {
      if (auto* node = dynamic_cast<diagram::FluirNode*>(item);
          node != nullptr && node->parentItem() == nullptr && node->id() == id) {
        return *node;
      }
    }
    throw std::logic_error("node not found");
  }

  void expectSizeAllowed(const diagram::FluirNode& node) {
    const auto limits = node.sizeLimits();
    EXPECT_GE(node.location().width, limits.lower.x);
    EXPECT_GE(node.location().height, limits.lower.y);
    EXPECT_LE(node.location().width, limits.upper.x);
    EXPECT_LE(node.location().height, limits.upper.y);
  }

}  // namespace

TEST(TestAdd, BodyCompletionsAddPrototypeAtLocation) {
  Interaction h("interaction/fan_out.fl");
  auto& function = h.find<diagram::Function>(1);
  const pt::ParseTree before = h.tree();
  const auto completions = fluir::editor::Intelligence{}.completionsAt(before, {1});
  ASSERT_FALSE(completions.empty());

  for (const auto& completion : completions) {
    const fluir::ID id = nextId(before, {1});

    diagram::addNode(*function.body(), completion.prototype, POS);
    flushQueued();
    pt::ParseTree after = h.tree();
    EXPECT_EQ(h.doc().tree(), after) << completion.label;
    ASSERT_TRUE(bodyOf(after).nodes.contains(id)) << completion.label;
    const pt::Node added = bodyOf(after).nodes.at(id);
    bodyOf(after).nodes.erase(id);

    EXPECT_EQ(after, before) << completion.label;
    EXPECT_EQ(added, placedLike(completion.prototype, added)) << completion.label;
    EXPECT_EQ(locationOf(added).x, POS.x) << completion.label;
    EXPECT_EQ(locationOf(added).y, POS.y) << completion.label;
    EXPECT_EQ(locationOf(added).z, function.location().z + 1) << completion.label;
    expectSizeAllowed(childNode(*function.body(), id));

    h.stack().undo();
    flushQueued();
    EXPECT_EQ(h.tree(), before) << completion.label;
  }
}

TEST(TestAdd, TopLevelCompletionsAddPrototypeAtLocation) {
  Interaction h("read/multiple_empty_functions.fl");
  const pt::ParseTree before = h.tree();
  const auto completions = fluir::editor::Intelligence{}.topLevelCompletions(before);
  ASSERT_FALSE(completions.empty());

  for (const auto& completion : completions) {
    const fluir::ID id = nextId(before, {});

    diagram::addDeclaration(h.scene(), completion.prototype, POS);
    flushQueued();
    pt::ParseTree after = h.tree();
    EXPECT_EQ(h.doc().tree(), after) << completion.label;
    ASSERT_TRUE(after.declarations.contains(id)) << completion.label;
    const pt::Declaration added = after.declarations.at(id);
    after.declarations.erase(id);

    EXPECT_EQ(after, before) << completion.label;
    EXPECT_EQ(added, placedLike(completion.prototype, added)) << completion.label;
    EXPECT_EQ(locationOf(added).x, POS.x) << completion.label;
    EXPECT_EQ(locationOf(added).y, POS.y) << completion.label;
    EXPECT_EQ(locationOf(added).z, 0) << completion.label;
    expectSizeAllowed(topLevelNode(h.scene(), id));

    h.stack().undo();
    flushQueued();
    EXPECT_EQ(h.tree(), before) << completion.label;
  }
}

TEST(TestAdd, BranchIdsAreUniqueToBothBranches) {
  Interaction h("interaction/ported_conditional.fl");
  const fluir::FullID then{1, 2, fluir::editor::THEN_BRANCH_ID};
  pt::ParseTree expected = h.tree();
  auto& conditional = h.find<diagram::Conditional>(2);
  const fluir::ID id = nextId(expected, then);
  const pt::Node comment = pt::Comment{.id = fluir::INVALID_ID, .location = {}, .text = ""};

  diagram::addNode(*conditional.thenBranch(), comment, POS);
  flushQueued();

  const pt::ParseTree after = h.tree();
  const auto* added = fluir::editor::elementAt<pt::Comment>(after, {1, 2, fluir::editor::THEN_BRANCH_ID, id});
  ASSERT_NE(added, nullptr);
  EXPECT_EQ(added->location.z, conditional.location().z + 1);
  blockAt(expected, then)->nodes.emplace(id, *added);
  EXPECT_EQ(after, expected);
}
