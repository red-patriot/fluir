#ifndef FLUIR_EDITOR_DOCUMENT_MODULE_DOCUMENT_HPP
#define FLUIR_EDITOR_DOCUMENT_MODULE_DOCUMENT_HPP

#include <memory>
#include <QObject>
#include <QUndoStack>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Owns the parse tree and the undo/redo stack. */
  class ModuleDocument : public QObject {
    Q_OBJECT

   public:
    explicit ModuleDocument(pt::ParseTree tree, QObject* parent = nullptr);

    const pt::ParseTree& tree() const;
    QUndoStack& undoStack();
    /** Executes the given command on the tree and pushes it to the undo stack. */
    void push(std::unique_ptr<DocCommand> command);
    /** Legacy bridge only: swaps the tree without emitting `changed()`. */
    void replaceTree(pt::ParseTree tree);
    /** Undoes the last command. */
    void undo();
    /** Redoes the last undone command. */
    void redo();

   signals:
    /** Emitted once when a push, undo or redo moves a doc command. */
    void changed();
    /** Emitted once for any other undo stack index change. */
    void legacyChanged();

   private:
    pt::ParseTree tree_;
    bool docCommandRan_ = false; /**< Bridge only: tells doc commands from legacy ones. */
    QUndoStack undoStack_;
  };

}  // namespace fluir::editor

#endif
