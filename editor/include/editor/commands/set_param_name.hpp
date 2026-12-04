#ifndef FLUIR_EDITOR_COMMANDS_SET_PARAM_NAME_HPP
#define FLUIR_EDITOR_COMMANDS_SET_PARAM_NAME_HPP

#include <string>

#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Renames a parameter of the given function. */
  class SetParamName : public DocCommand {
   public:
    SetParamName(fluir::ID fnId, fluir::ID paramId, std::string name);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    void swap(pt::ParseTree& tree);

    fluir::ID fnId_;
    fluir::ID paramId_;
    std::string name_;
  };

}  // namespace fluir::editor

#endif
