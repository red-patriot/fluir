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
    /** Emitted once per undo stack index change. */
    void changed();

   private:
    pt::ParseTree tree_;
    QUndoStack undoStack_;
  };

}  // namespace fluir::editor

#endif
