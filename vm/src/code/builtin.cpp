#include "vm/code/builtin.hpp"

#include <iostream>

#include "vm/code/value.hpp"

namespace fluir {
  using namespace std::string_view_literals;

  namespace stdlib {
    void print(std::span<const code::Value> in, std::span<code::Value>) {
      const auto& arg = in.front();
      std::cout << arg << '\n';
    }

    void strcat(std::span<const code::Value> in, std::span<code::Value> out) {
      const auto& arg1 = in[0].asStr();
      const auto& arg2 = in[1].asStr();
      auto& ret = out[0];

      ret = code::Value{String{arg1.size() + arg2.size()}};
      auto* chars = ret.asStr().chars();
      std::memcpy(chars, arg1.chars(), arg1.size());
      std::memcpy(chars + arg1.size(), arg2.chars(), arg2.size());
    }

    void strlen(std::span<const code::Value> in, std::span<code::Value> out) {
      const auto& arg = in.front().asStr();
      auto& ret = out.front();
      ret = code::Value{arg.size()};
    }
  }  // namespace stdlib

  std::ostream& operator<<(std::ostream& os, const code::Value& value) {
    switch (value.type()) {
      case code::PrimitiveType::EMPTY:
        os << "NULL";
        break;
      case code::PrimitiveType::F64:
        os << value.asF64();
        break;
      case code::PrimitiveType::I8:
        os << value.asI8();
        break;
      case code::PrimitiveType::I16:
        os << value.asI16();
        break;
      case code::PrimitiveType::I32:
        os << value.asI32();
        break;
      case code::PrimitiveType::I64:
        os << value.asI64();
        break;
      case code::PrimitiveType::U8:
        os << (int)value.asU8();
        break;
      case code::PrimitiveType::U16:
        os << value.asU16();
        break;
      case code::PrimitiveType::U32:
        os << value.asU32();
        break;
      case code::PrimitiveType::U64:
        os << value.asU64();
        break;
      case code::PrimitiveType::STR:
        os << value.asStr().view();
        break;
      case code::PrimitiveType::BOOL:
        os << (value.asBool() ? "true"sv : "false"sv);
        break;
    }

    return os;
  }

}  // namespace fluir
