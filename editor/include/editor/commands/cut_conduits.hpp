#ifndef FLUIR_EDITOR_COMMANDS_CUT_CONDUITS_HPP
#define FLUIR_EDITOR_COMMANDS_CUT_CONDUITS_HPP

#include <functional>
#include <vector>

#include "compiler/frontend/parse_tree/parse_tree.hpp"
#include "compiler/models/id.hpp"

namespace fluir::editor {
  /** Drops outputs matching toCut, and conduits matching fromCut or left empty.
   * \return the originals of the conduits touched. */
  std::vector<pt::Conduit> cutConduits(pt::Block& block,
                                       const std::function<bool(const pt::Conduit&)>& fromCut,
                                       const std::function<bool(const pt::Conduit::Output&)>& toCut);

  /** Drops all conduits wired to or from the given id.
   * \return the originals of the conduits touched. */
  std::vector<pt::Conduit> cutConduitsAt(pt::Block& block, fluir::ID id);

  /** Restores the original conduits. */
  void restoreConduits(pt::Block& block, const std::vector<pt::Conduit>& originals);
}  // namespace fluir::editor

#endif
