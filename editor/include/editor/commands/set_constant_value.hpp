#ifndef FLUIR_EDITOR_COMMANDS_SET_CONSTANT_VALUE_HPP
#define FLUIR_EDITOR_COMMANDS_SET_CONSTANT_VALUE_HPP

#include <string>

#include "compiler/models/id.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Sets a constant's literal text. */
  class SetConstantValue : public DocCommand {
   public:
    SetConstantValue(fluir::FullID constantID, std::string value);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    void swap(pt::ParseTree& tree);

    fluir::FullID constantID_;
    std::string value_;
  };

}  // namespace fluir::editor

#endif
