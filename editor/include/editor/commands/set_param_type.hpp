#ifndef FLUIR_EDITOR_COMMANDS_SET_PARAM_TYPE_HPP
#define FLUIR_EDITOR_COMMANDS_SET_PARAM_TYPE_HPP

#include <string>

#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Sets the type of a parameter of the given function. */
  class SetParamType : public DocCommand {
   public:
    SetParamType(fluir::ID fnId, fluir::ID paramId, std::string type);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    void swap(pt::ParseTree& tree);

    fluir::ID fnId_;
    fluir::ID paramId_;
    std::string type_;
  };

}  // namespace fluir::editor

#endif
