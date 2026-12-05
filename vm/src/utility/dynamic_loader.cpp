#include "vm/utility/dynamic_loader.hpp"

#include <ranges>
#include <unordered_map>

#include "vm/code/builtin.hpp"

namespace fluir::utility {
  bool loadStdLib(const std::span<code::ImportSymbol>& imports, DynamicSymbols& symbols) {
    static const std::unordered_map<std::string_view, DynamicFunc> STDLIB_BUILTINS{
      {"stdlib::print", DynamicFunc{.func = stdlib::print, .arity = 1, .returns = 0}}};

    auto importsI = imports.begin();
    auto symbolsI = symbols.begin();
    bool finished = true;

    for (; symbolsI != symbols.end(); ++importsI, ++symbolsI) {
      if (symbolsI->func) {
        // This symbol was already loaded, so skip it
        continue;
      }
      if (auto found = STDLIB_BUILTINS.find(importsI->name); found != STDLIB_BUILTINS.end()) {
        *symbolsI = found->second;
        continue;
      }
      // The import cannot be loaded by this routine.
      // Mark it as so, and load the rest of the symbols
      finished = false;
    }

    return finished;
  }
}  // namespace fluir::utility
