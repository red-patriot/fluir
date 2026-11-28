#include "editor/diagram/comment.hpp"

#include <memory>
#include <QPainter>
#include <string>
#include <utility>

#include "editor/commands/set_comment_text.hpp"
#include "editor/diagram/terminal.hpp"
#include "editor/scene/item_style.hpp"
#include "editor/scene/module_scene.hpp"
#include "editor/view/draw/comment.hpp"

namespace fluir::editor::diagram {

  Comment::Comment(pt::Comment data, const EditorContext& ctx, QGraphicsItem* parent) :
    FluirNode(ctx, parent),
    data_(std::move(data)),
    terminals_(addTerminals(*this, draw::anchors(data_, frame(), ctx.layout), ctx)),
    text_(new shape::TextEdit({.get = [this] { return data_.text; },
                               .set =
                                 [this](std::string text) {
                                   ModuleScene::of(*this).execute(
                                     std::make_unique<SetCommentText>(fullIdOf(*this), std::move(text)));
                                 },
                               .onClick = [this] { selectAlone(); }},
                              FieldLook::Text,
                              ctx,
                              *this)) {
    init(draw::resizePart(data_));
    arrange();
  }

  void Comment::show(const pt::Comment& data) {
    prepareGeometryChange();
    data_ = data;
    redisplay();
    text_->refresh();
  }

  Limits<Vec2i> Comment::sizeLimits() const { return draw::sizeLimits(data_); }

  void Comment::arrange() {
    moveTerminals(terminals_, draw::anchors(data_, frame(), ctx_.layout));
    text_->place(trimOverlaps(commentBodyRect(frame(), ctx_.layout), *this));
  }

  void Comment::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    style::shell(*painter, boundingRect(), draw::color(data_, ctx_.theme), ctx_);
    style::tag(*painter, QRectF(0, 0, boundingRect().width(), ctx_.layout.headerH()), "//", ctx_);
  }

}  // namespace fluir::editor::diagram
