#include "editor/commands/add_port.hpp"

#include <stdexcept>
#include <utility>

#include <fmt/format.h>

#include "editor/commands/find_port.hpp"
#include "editor/document/tree_path.hpp"

namespace fluir::editor {

  AddPort::AddPort(fluir::FullID conditionalId, bool output, pt::BlockPort data) :
    conditionalId_(std::move(conditionalId)), output_(output), data_(data) { }

  void AddPort::execute(pt::ParseTree& tree) {
    auto* conditional = elementAt<pt::Conditional>(tree, conditionalId_);
    if (!conditional) {
      return;
    }
    if (findPort(*conditional, data_.innerId)) {
      throw std::logic_error(fmt::format("AddPort: inner id {} is already in use", data_.innerId));
    }
    (output_ ? conditional->outputs : conditional->inputs).push_back(data_);
  }

  void AddPort::undo(pt::ParseTree& tree) {
    if (auto* conditional = elementAt<pt::Conditional>(tree, conditionalId_); conditional) {
      std::erase_if(output_ ? conditional->outputs : conditional->inputs,
                    [this](const pt::BlockPort& port) { return port.innerId == data_.innerId; });
    }
  }

}  // namespace fluir::editor
