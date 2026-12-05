#ifndef FLUIR_VM_CODE_DYNAMIC_HPP
#define FLUIR_VM_CODE_DYNAMIC_HPP

#include <cstdint>
#include <vector>

#include "vm/code/native_func.hpp"

namespace fluir {
  /** Represents a function that has been dynamically loaded */
  struct DynamicFunc {
    NativeFunc func;      /**< The function to call */
    std::uint8_t arity;   /**< The arity of func */
    std::uint8_t returns; /**< The return-count of func */
    // TODO: Support dynamically-loaded fluir functions as well
  };

  using DynamicSymbols = std::vector<DynamicFunc>;

  /** A sentinal value used as a placeholder for an unloaded dynamic func */
  inline constexpr DynamicFunc EMPTY_DYNAMIC_FUNC = {
    .func = nullptr,
    .arity = 0,
    .returns = 0,
  };
}  // namespace fluir

#endif
