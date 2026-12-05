#ifndef FLUIR_VM_UTILITY_DYNAMIC_LOADER_HPP
#define FLUIR_VM_UTILITY_DYNAMIC_LOADER_HPP

#include <span>

#include "vm/code/byte_code.hpp"
#include "vm/code/dynamic.hpp"

namespace fluir::utility {
  /** Dynamically loads symbols from the builtin standard library.
   *
   * \param imports The symbols that need to be dynamically loaded
   * \param symbols Writes found symbols into this array, matching indices from imports
   *
   * \return true if all symbols from imports have been loaded, false if there are missing symbols
   */
  bool loadStdLib(const std::span<code::ImportSymbol>& imports, DynamicSymbols& symbols);
}  // namespace fluir::utility

#endif  // FLUIR_DYNAMIC_LOADER_HPP
