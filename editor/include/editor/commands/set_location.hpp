#ifndef FLUIR_EDITOR_COMMANDS_SET_LOCATION_HPP
#define FLUIR_EDITOR_COMMANDS_SET_LOCATION_HPP

#include "compiler/models/id.hpp"
#include "compiler/models/location.hpp"
#include "editor/document/doc_command.hpp"

namespace fluir::editor {

  /** Sets the location of an element */
  class SetLocation : public DocCommand {
   public:
    SetLocation(fluir::FullID elementID, FlowGraphLocation location);

    void execute(pt::ParseTree& tree) override;
    void undo(pt::ParseTree& tree) override;

   private:
    void swap(pt::ParseTree& tree);

    fluir::FullID elementID_;
    FlowGraphLocation location_;
  };

}  // namespace fluir::editor

#endif
