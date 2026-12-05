#include "vm/utility/dynamic_loader.hpp"

#include <gtest/gtest.h>

#include "vm/code/builtin.hpp"
#include "vm/code/byte_code.hpp"
#include "vm/code/dynamic.hpp"

namespace fc = fluir::code;

TEST(TestDynamicLoader, LoadsPrintBuiltin) {
  std::vector<fc::ImportSymbol> imports{fc::ImportSymbol{.name = "stdlib::print"}};
  fluir::DynamicSymbols actual{1, fluir::EMPTY_DYNAMIC_FUNC};

  EXPECT_TRUE(fluir::utility::loadStdLib(imports, actual));

  EXPECT_EQ(&fluir::stdlib::print, actual.at(0).func);
  EXPECT_EQ(1, actual.at(0).arity);
  EXPECT_EQ(0, actual.at(0).returns);
}

TEST(TestDynamicLoader, ReturnsFalseOnOtherSymbol) {
  std::vector<fc::ImportSymbol> imports{fc::ImportSymbol{.name = "some_unknown_func"}};
  fluir::DynamicSymbols actual{1, fluir::EMPTY_DYNAMIC_FUNC};

  EXPECT_FALSE(fluir::utility::loadStdLib(imports, actual));
  EXPECT_EQ(nullptr, actual.at(0).func);
}
