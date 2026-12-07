#include "vm/code/builtin.hpp"

#include <algorithm>
#include <tuple>

#include <gtest/gtest.h>

#include "vm/code/dynamic.hpp"
#include "vm/code/value.hpp"

namespace fc = fluir::code;
namespace stdlib = fluir::stdlib;
using std::tuple;
using namespace fluir::code::value_literals;
using fluir::createStaticString;

class TestBuiltinFunc : public ::testing::TestWithParam<tuple<fc::Value, std::vector<fc::Value>, fluir::DynamicFunc>> {
};

TEST_P(TestBuiltinFunc, Test) {
  const auto& [expected, args, callee] = GetParam();

  std::vector<fc::Value> stack{static_cast<size_t>(callee.arity + callee.returns), fc::Value{}};
  const auto argsBegin = std::next(stack.begin(), callee.returns);
  std::copy(args.begin(), args.end(), argsBegin);
  std::span arguments{argsBegin, stack.end()};
  std::span returns{stack.begin(), argsBegin};

  callee.func(arguments, returns);

  EXPECT_EQ(expected, stack.front());
}

static const fluir::DynamicFunc strcatFunc{.func = &stdlib::strcat, .arity = 2, .returns = 1};

INSTANTIATE_TEST_SUITE_P(
  Strcat,
  TestBuiltinFunc,
  ::testing::Values(tuple{""_str, std::vector{""_str, ""_str}, strcatFunc},
                    tuple{"asdf"_str, std::vector{"asdf"_str, ""_str}, strcatFunc},
                    tuple{"asdf"_str, std::vector{""_str, "asdf"_str}, strcatFunc},
                    tuple{createStaticString("hello there"), std::vector{"hello "_str, "there"_str}, strcatFunc}));

static const fluir::DynamicFunc strlenFunc{.func = &stdlib::strlen, .arity = 1, .returns = 1};

INSTANTIATE_TEST_SUITE_P(Strlen,
                         TestBuiltinFunc,
                         ::testing::Values(tuple{0_u64, std::vector{""_str}, strlenFunc},
                                           tuple{5_u64, std::vector{"hello"_str}, strlenFunc},
                                           tuple{11_u64, std::vector{"hello there"_str}, strlenFunc}));
