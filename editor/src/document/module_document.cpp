#include "editor/document/module_document.hpp"

#include <QUndoCommand>
#include <utility>

namespace fluir::editor {
  namespace {

    /** Lets the undo stack drive a `DocCommand` over the document's tree. */
    class Adaptor : public QUndoCommand {
     public:
      Adaptor(pt::ParseTree& tree, bool& ran, std::unique_ptr<DocCommand> command) :
        tree_(tree), ran_(ran), command_(std::move(command)) { }

      void redo() override {
        command_->execute(tree_);
        ran_ = true;
      }
      void undo() override {
        command_->undo(tree_);
        ran_ = true;
      }

     private:
      pt::ParseTree& tree_;
      bool& ran_;
      std::unique_ptr<DocCommand> command_;
    };

  }  // namespace

  ModuleDocument::ModuleDocument(pt::ParseTree tree, QObject* parent) : QObject(parent), tree_(std::move(tree)) {
    connect(&undoStack_, &QUndoStack::indexChanged, this, [this] {
      if (std::exchange(docCommandRan_, false)) {
        emit changed();
      } else {
        emit legacyChanged();
      }
    });
  }

  const pt::ParseTree& ModuleDocument::tree() const { return tree_; }

  QUndoStack& ModuleDocument::undoStack() { return undoStack_; }

  void ModuleDocument::push(std::unique_ptr<DocCommand> command) {
    // Stack executes the command on push
    undoStack_.push(new Adaptor(tree_, docCommandRan_, std::move(command)));
  }

  void ModuleDocument::replaceTree(pt::ParseTree tree) { tree_ = std::move(tree); }

  void ModuleDocument::undo() { undoStack_.undo(); }

  void ModuleDocument::redo() { undoStack_.redo(); }

}  // namespace fluir::editor
