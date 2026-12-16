#ifndef FLUIR_COMPILER_TYPES_FUNCTION_TYPE_HPP
#define FLUIR_COMPILER_TYPES_FUNCTION_TYPE_HPP

#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

#include "compiler/types/type.hpp"

namespace fluir::types {

  /** Represents the type signature of a function */
  class FunctionType {
    // TODO: Fold this into the existing type system
   public:
    enum class Source {
      USER_DEF, /** This function is defined by the user */
      BUILTIN,  /** This function is a builtin */
    };
    using enum Source;

    FunctionType(std::vector<TypePtr> parameters, TypePtr returnType, Source source = USER_DEF) :
      parameters_(std::move(parameters)), returnType_(returnType), src_(source) { }

    [[nodiscard]] const std::vector<TypePtr>& parameters() const { return parameters_; }
    [[nodiscard]] TypePtr returnType() const { return returnType_; }
    [[nodiscard]] Source source() const { return src_; }

    friend bool operator==(const FunctionType&, const FunctionType&) = default;

   private:
    std::vector<TypePtr> parameters_; /**< The types of this function's parameters */
    TypePtr returnType_;              /**< The return type of this function */
    Source src_;                      /**< The source of this function's definition */
  };

  using FunctionTypePtr = FunctionType const*;

}  // namespace fluir::types

template <>
struct std::hash<fluir::types::FunctionType> {
  size_t operator()(const fluir::types::FunctionType& func) const noexcept;
};

#endif
