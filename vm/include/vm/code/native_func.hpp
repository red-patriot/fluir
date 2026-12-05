#ifndef FLUIR_VM_CODE_NATIVE_FUNC_HPP
#define FLUIR_VM_CODE_NATIVE_FUNC_HPP

#include <span>
#include <string_view>
#include <unordered_map>

#include "vm/code/value.hpp"
#include "vm/machine/call_frame.hpp"

namespace fluir {
  typedef void (*NativeFunction)(CallFrame&);

  using NativeFunctionsMap = std::unordered_map<std::string_view, NativeFunction>;

  /** A native function that can be called from the fluir VM */
  typedef void (*NativeFunc)(std::span<const code::Value> in, std::span<code::Value> out);
}  // namespace fluir

#endif
