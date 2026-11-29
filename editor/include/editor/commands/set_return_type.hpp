#ifndef FLUIR_EDITOR_COMMANDS_SET_RETURN_TYPE_HPP
#define FLUIR_EDITOR_COMMANDS_SET_RETURN_TYPE_HPP

#include <string>

#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Sets the return type of the given function. */
  class SetReturnType : public DocCommand {
   public:
    SetReturnType(fluir::ID fnId, std::string type);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    void swap(pt::ParseTree& tree);

    fluir::ID fnId_;
    std::string type_;
  };

}  // namespace fluir::editor

#endif
