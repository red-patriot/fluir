#include "editor/commands/cut_conduits.hpp"

#include <algorithm>
#include <iterator>

namespace fluir::editor {

  std::vector<pt::Conduit> cutConduits(pt::Block& block,
                                       const std::function<bool(const pt::Conduit&)>& fromCut,
                                       const std::function<bool(const pt::Conduit::Output&)>& toCut) {
    std::vector<pt::Conduit> originals;
    for (auto i = block.conduits.begin(); i != block.conduits.end();) {
      pt::Conduit& conduit = i->second;
      const bool cutAtSource = fromCut(conduit);
      if (!cutAtSource && std::ranges::none_of(conduit.children, toCut)) {
        ++i;
        continue;
      }
      originals.push_back(conduit);
      std::erase_if(conduit.children, toCut);
      i = cutAtSource || conduit.children.empty() ? block.conduits.erase(i) : std::next(i);
    }
    return originals;
  }

  std::vector<pt::Conduit> cutConduitsAt(pt::Block& block, fluir::ID id) {
    return cutConduits(
      block,
      [id](const pt::Conduit& conduit) { return conduit.input == id; },
      [id](const pt::Conduit::Output& output) { return output.target == id; });
  }

  void restoreConduits(pt::Block& block, const std::vector<pt::Conduit>& originals) {
    for (const pt::Conduit& conduit : originals) {
      block.conduits.insert_or_assign(conduit.id, conduit);
    }
  }

}  // namespace fluir::editor
