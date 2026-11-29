#ifndef FLUIR_EDITOR_COMMANDS_RENAME_HPP
#define FLUIR_EDITOR_COMMANDS_RENAME_HPP

#include <string>

#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Renames the given function. */
  class Rename : public DocCommand {
   public:
    Rename(fluir::ID fnId, std::string name);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    void swap(pt::ParseTree& tree);

    fluir::ID fnId_;
    std::string name_;
  };

}  // namespace fluir::editor

#endif
