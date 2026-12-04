#include "editor/commands/find_port.hpp"

#include <algorithm>
#include <array>
#include <ranges>
#include <span>

namespace fluir::editor {

  pt::BlockPort* findPort(pt::Conditional& conditional, fluir::ID innerId) {
    auto ports =
      std::array{std::span{&conditional.condition, 1}, std::span{conditional.inputs}, std::span{conditional.outputs}} |
      std::views::join;
    const auto port = std::ranges::find(ports, innerId, &pt::BlockPort::innerId);
    return port != ports.end() ? &*port : nullptr;
  }

}  // namespace fluir::editor
