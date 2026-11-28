#ifndef FLUIR_EDITOR_SCENE_MODULE_SCENE_HPP
#define FLUIR_EDITOR_SCENE_MODULE_SCENE_HPP

#include <memory>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QUndoStack>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/core/editor_context.hpp"
#include "editor/core/intelligence.hpp"
#include "editor/document/doc_command.hpp"
#include "editor/document/module_document.hpp"

namespace fluir::editor {

  /** A module's data-flow diagram. Its items push their edits onto `doc`'s stack and ask `intelligence` what to offer.
   */
  class ModuleScene : public QGraphicsScene {
    Q_OBJECT

   public:
    ModuleScene(const EditorContext& ctx,
                ModuleDocument& doc,
                const Intelligence& intelligence,
                QObject* parent = nullptr) :
      QGraphicsScene(parent), ctx_(ctx), doc_(doc), intelligence_(intelligence) { }

    /** The scene `item` is in. */
    static ModuleScene& of(const QGraphicsItem& item) { return static_cast<ModuleScene&>(*item.scene()); }

    const EditorContext& context() const { return ctx_; }
    QUndoStack& undoStack() const { return doc_.undoStack(); }
    /** Executes the given command on the current document. */
    void execute(std::unique_ptr<DocCommand> command);
    const pt::ParseTree& tree() const { return doc_.tree(); }
    const Intelligence& intelligence() const { return intelligence_; }

    const pt::Header& header() const { return header_; }
    void setHeader(const pt::Header& header) { header_ = header; }

   protected:
    /** Escape clears the selection and Delete removes it, unless the focused item took the key. */
    void keyPressEvent(QKeyEvent* event) override;
    void contextMenuEvent(QGraphicsSceneContextMenuEvent* event) override;

   private:
    const EditorContext& ctx_;
    ModuleDocument& doc_;
    const Intelligence& intelligence_;
    pt::Header header_;
  };

}  // namespace fluir::editor

#endif
