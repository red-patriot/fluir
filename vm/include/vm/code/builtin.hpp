#ifndef FLUIR_VM_CODE_BUILTIN_HPP
#define FLUIR_VM_CODE_BUILTIN_HPP

#include <ostream>

#include "vm/code/native_func.hpp"

namespace fluir {
  namespace stdlib {
    void print(std::span<const code::Value> in, std::span<code::Value> out);
  }

  std::ostream& operator<<(std::ostream& os, const code::Value& value);
}  // namespace fluir
#endif
