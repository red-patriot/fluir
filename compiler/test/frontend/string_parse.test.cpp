#include <tuple>

#include <gtest/gtest.h>

#include "compiler/frontend/text_parse.hpp"

using std::tuple;
using namespace std::string_literals;
using namespace std::string_view_literals;

class TestStringEscape : public testing::TestWithParam<tuple<std::string_view, std::string_view>> { };

TEST_P(TestStringEscape, Test) {
  const auto& [expected, raw] = GetParam();

  auto actual = fluir::fe::parseEscapes(raw);
  EXPECT_TRUE(actual.has_value());

  EXPECT_EQ(expected, *actual);
}

INSTANTIATE_TEST_SUITE_P(Whitespace,
                         TestStringEscape,
                         ::testing::Values(tuple{"With\nNewline"sv, R"(With\nNewline)"sv},
                                           tuple{"With\n\nNewlines"sv, R"(With\n\nNewlines)"sv},
                                           tuple{"With\tTab"sv, R"(With\tTab)"sv},
                                           tuple{"With Space"sv, R"(With\sSpace)"sv},
                                           tuple{"With\rCarriageReturn"sv, R"(With\rCarriageReturn)"sv}));

INSTANTIATE_TEST_SUITE_P(SpecialChars, TestStringEscape, ::testing::Values(tuple{"With\\Slash"sv, R"(With\\Slash)"sv}));
