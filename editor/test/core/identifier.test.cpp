#include "editor/core/identifier.hpp"

#include <functional>
#include <string_view>
#include <tuple>

#include <gtest/gtest.h>

using std::tuple;

using fluir::editor::isValidIdentifier;
using fluir::editor::isValidQualifiedIdentifier;

class TestIdentifier
  : public ::testing::TestWithParam<tuple<bool, std::string_view, std::function<bool(std::string_view)>>> { };

TEST_P(TestIdentifier, Test) {
  const auto& [expected, str, validator] = GetParam();

  auto actual = validator(str);

  EXPECT_EQ(expected, actual);
}

using namespace std::string_view_literals;

INSTANTIATE_TEST_SUITE_P(IsValidIdentifier,
                         TestIdentifier,
                         ::testing::Values(tuple{true, "f"sv, &isValidIdentifier},
                                           tuple{true, "_"sv, &isValidIdentifier},
                                           tuple{true, "_x1"sv, &isValidIdentifier},
                                           tuple{true, "add_two"sv, &isValidIdentifier},
                                           tuple{true, "A9"sv, &isValidIdentifier},
                                           tuple{false, "", &isValidIdentifier},
                                           tuple{false, "1f", &isValidIdentifier},
                                           tuple{false, "a-b", &isValidIdentifier},
                                           tuple{false, "a b", &isValidIdentifier},
                                           tuple{false, "é", &isValidIdentifier},
                                           tuple{false, "a.b", &isValidIdentifier}));

INSTANTIATE_TEST_SUITE_P(IsValidQualifiedIdentifier,
                         TestIdentifier,
                         ::testing::Values(tuple{true, "f"sv, &isValidQualifiedIdentifier},
                                           tuple{true, "_"sv, &isValidQualifiedIdentifier},
                                           tuple{true, "_x1"sv, &isValidQualifiedIdentifier},
                                           tuple{true, "add_two"sv, &isValidQualifiedIdentifier},
                                           tuple{true, "A9"sv, &isValidQualifiedIdentifier},
                                           tuple{true, "a.b", &isValidQualifiedIdentifier},
                                           tuple{true, "namespace.target", &isValidQualifiedIdentifier},
                                           tuple{true, ".globalnamespace.target", &isValidQualifiedIdentifier},
                                           tuple{false, "", &isValidQualifiedIdentifier},
                                           tuple{false, "1f", &isValidQualifiedIdentifier},
                                           tuple{false, "a-b", &isValidQualifiedIdentifier},
                                           tuple{false, "a b", &isValidQualifiedIdentifier},
                                           tuple{false, "é", &isValidQualifiedIdentifier},
                                           tuple{false, "namespace .target", &isValidQualifiedIdentifier},
                                           tuple{false, ".1globalnamespace. targ-et", &isValidQualifiedIdentifier},
                                           tuple{false, ""sv, &isValidQualifiedIdentifier}));
