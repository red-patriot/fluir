#include "vm/machine/vm.hpp"

#include <array>
#include <numeric>
#include <ranges>
#include <tuple>

#include <gtest/gtest.h>

namespace fc = fluir::code;
using enum fluir::code::Instruction;
using namespace fluir::code::value_literals;
using std::tuple;

TEST(TestVM, ExecEmptyFunction) {
  fluir::code::ByteCode code{.header = {}, .chunks = {fc::Chunk{.name = "main", .code = {EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
}

TEST(TestVM, ExecuteSimpleAddition) {
  fluir::code::ByteCode code{.header = {},
                             .constants = {1.2_f64, 2.5_f64},
                             .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, F64_ADD, EXIT}}}};
  double expected = 3.7;

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_DOUBLE_EQ(expected, uut.viewStack().back().asF64());
}

TEST(TestVM, ExecuteSimpleSubtraction) {
  fluir::code::ByteCode code{.header = {},
                             .constants = {1.2_f64, 2.5_f64},
                             .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, F64_SUB, EXIT}}}};
  double expected = -1.3;

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_DOUBLE_EQ(expected, uut.viewStack().back().asF64());
}

TEST(TestVM, ExecuteSimpleMultiply) {
  fluir::code::ByteCode code{.header = {},
                             .constants = {1.2_f64, 2.5_f64},
                             .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, F64_MUL, EXIT}}}};
  double expected = 3.0;

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_DOUBLE_EQ(expected, uut.viewStack().back().asF64());
}

TEST(TestVM, ExecuteSimpleDivide) {
  fluir::code::ByteCode code{.header = {},
                             .constants = {1.2_f64, 2.5_f64},
                             .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, F64_DIV, EXIT}}}};
  double expected = 0.48;

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_DOUBLE_EQ(expected, uut.viewStack().back().asF64());
}

TEST(TestVM, PushAndPopCorrectly) {
  fluir::code::ByteCode code{.header = {},
                             .constants = {1.2_f64, 2.5_f64},
                             .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, F64_DIV, POP, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(0, uut.viewStack().size());
}

TEST(TestVM, AddI64) {
  std::int64_t expected = 37;

  fc::ByteCode code{.header = {},
                    .constants = {12_i64, 25_i64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_ADD, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI64());
}

TEST(TestVM, SubtractI64) {
  std::int64_t expected = -13;

  fc::ByteCode code{.header = {},
                    .constants = {12_i64, 25_i64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_SUB, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI64());
}

TEST(TestVM, MultiplyI64) {
  std::int64_t expected = 10;

  fc::ByteCode code{.header = {},
                    .constants = {2_i64, 5_i64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_MUL, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI64());
}

TEST(TestVM, DivideI64) {
  std::int64_t expected = 3;

  fc::ByteCode code{.header = {},
                    .constants = {12_i64, 4_i64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_DIV, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI64());
}

TEST(TestVM, NegateI64) {
  std::int64_t expected = -5;
  fc::ByteCode code{
    .header = {}, .constants = {5_i64}, .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, I64_NEG, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI64());
}

TEST(TestVM, AddI32) {
  std::int32_t expected = 37;

  fc::ByteCode code{.header = {},
                    .constants = {12_i32, 25_i32},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_ADD, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI32());
}

TEST(TestVM, SubtractI32) {
  std::int32_t expected = -13;

  fc::ByteCode code{.header = {},
                    .constants = {12_i32, 25_i32},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_SUB, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI32());
}

TEST(TestVM, MultiplyI32) {
  std::int32_t expected = 10;

  fc::ByteCode code{.header = {},
                    .constants = {2_i32, 5_i32},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_MUL, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI32());
}

TEST(TestVM, DivideI32) {
  std::int32_t expected = 3;

  fc::ByteCode code{.header = {},
                    .constants = {12_i32, 4_i32},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_DIV, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI32());
}

TEST(TestVM, NegateI32) {
  std::int32_t expected = -5;
  fc::ByteCode code{
    .header = {}, .constants = {5_i32}, .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, I64_NEG, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI32());
}

TEST(TestVM, AddI16) {
  std::int16_t expected = 37;

  fc::ByteCode code{.header = {},
                    .constants = {12_i16, 25_i16},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_ADD, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI16());
}

TEST(TestVM, SubtractI16) {
  std::int16_t expected = -13;

  fc::ByteCode code{.header = {},
                    .constants = {12_i16, 25_i16},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_SUB, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI16());
}

TEST(TestVM, MultiplyI16) {
  std::int16_t expected = 10;

  fc::ByteCode code{.header = {},
                    .constants = {2_i16, 5_i16},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_MUL, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI16());
}

TEST(TestVM, DivideI16) {
  std::int16_t expected = 3;

  fc::ByteCode code{.header = {},
                    .constants = {12_i16, 4_i16},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_DIV, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI16());
}

TEST(TestVM, NegateI16) {
  std::int16_t expected = -5;
  fc::ByteCode code{
    .header = {}, .constants = {5_i16}, .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, I64_NEG, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI16());
}

TEST(TestVM, AddI8) {
  std::int8_t expected = 37;

  fc::ByteCode code{.header = {},
                    .constants = {12_i8, 25_i8},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_ADD, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI8());
}

TEST(TestVM, SubtractI8) {
  std::int8_t expected = -13;

  fc::ByteCode code{.header = {},
                    .constants = {12_i8, 25_i8},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_SUB, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI8());
}

TEST(TestVM, MultiplyI8) {
  std::int8_t expected = 10;

  fc::ByteCode code{.header = {},
                    .constants = {2_i8, 5_i8},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_MUL, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI8());
}

TEST(TestVM, DivideI8) {
  std::int8_t expected = 3;

  fc::ByteCode code{.header = {},
                    .constants = {12_i8, 4_i8},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_DIV, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI8());
}

TEST(TestVM, NegateI8) {
  std::int8_t expected = -5;
  fc::ByteCode code{
    .header = {}, .constants = {5_i8}, .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, I64_NEG, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI8());
}

TEST(TestVM, AddU64) {
  std::uint64_t expected = 37;

  fc::ByteCode code{.header = {},
                    .constants = {12_u64, 25_u64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_ADD, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU64());
}

TEST(TestVM, SubtractU64) {
  std::uint64_t expected = -13;

  fc::ByteCode code{.header = {},
                    .constants = {12_u64, 25_u64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_SUB, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU64());
}

TEST(TestVM, MultiplyU64) {
  std::uint64_t expected = 10;

  fc::ByteCode code{.header = {},
                    .constants = {2_u64, 5_u64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_MUL, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU64());
}

TEST(TestVM, DivideU64) {
  std::uint64_t expected = 3;

  fc::ByteCode code{.header = {},
                    .constants = {12_u64, 4_u64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_DIV, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU64());
}

TEST(TestVM, AddU32) {
  std::uint32_t expected = 37;

  fc::ByteCode code{.header = {},
                    .constants = {12_u32, 25_u32},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_ADD, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU32());
}

TEST(TestVM, SubtractU32) {
  std::uint32_t expected = -13;

  fc::ByteCode code{.header = {},
                    .constants = {12_u32, 25_u32},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_SUB, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU32());
}

TEST(TestVM, MultiplyU32) {
  std::uint32_t expected = 10;

  fc::ByteCode code{.header = {},
                    .constants = {2_u32, 5_u32},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_MUL, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU32());
}

TEST(TestVM, DivideU32) {
  std::uint32_t expected = 3;

  fc::ByteCode code{.header = {},
                    .constants = {12_u32, 4_u32},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_DIV, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU32());
}

TEST(TestVM, AddU16) {
  std::uint16_t expected = 37;

  fc::ByteCode code{.header = {},
                    .constants = {12_u16, 25_u16},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_ADD, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU16());
}

TEST(TestVM, SubtractU16) {
  std::uint16_t expected = -13;

  fc::ByteCode code{.header = {},
                    .constants = {12_u16, 25_u16},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_SUB, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU16());
}

TEST(TestVM, MultiplyU16) {
  std::uint16_t expected = 10;

  fc::ByteCode code{.header = {},
                    .constants = {2_u16, 5_u16},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_MUL, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU16());
}

TEST(TestVM, DivideU16) {
  std::uint16_t expected = 3;

  fc::ByteCode code{.header = {},
                    .constants = {12_u16, 4_u16},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_DIV, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU16());
}

TEST(TestVM, AddU8) {
  std::uint8_t expected = 37;

  fc::ByteCode code{.header = {},
                    .constants = {12_u8, 25_u8},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_ADD, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU8());
}

TEST(TestVM, SubtractU8) {
  std::uint8_t expected = -13;

  fc::ByteCode code{.header = {},
                    .constants = {12_u8, 25_u8},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_SUB, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU8());
}

TEST(TestVM, MultiplyU8) {
  std::uint8_t expected = 10;

  fc::ByteCode code{.header = {},
                    .constants = {2_u8, 5_u8},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_MUL, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU8());
}

TEST(TestVM, DivideU8) {
  std::uint8_t expected = 3;

  fc::ByteCode code{.header = {},
                    .constants = {12_u8, 4_u8},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_DIV, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asU8());
}

TEST(TestVM, SetValConsumes) {
  auto expected = 4;
  fluir::code::ByteCode code{.header = {},
                             .constants = {3_i8, 3_u8},
                             .chunks = {fc::Chunk{.name = "main", .code = {RESERVE, 1, PUSH, 0, SET_VAL, 0, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(1, uut.viewStack().size());
}

TEST(TestVM, GetSetValues) {
  auto expected = 4;
  fluir::code::ByteCode code{
    .header = {},
    .constants = {3_i8, 3_u8},
    .chunks = {
      fc::Chunk{.name = "main", .code = {RESERVE, 1, PUSH, 0, SET_VAL, 0, GET_VAL, 0, I64_INC, SET_VAL, 0, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_DOUBLE_EQ(expected, uut.viewStack().back().asI8());
}

TEST(TestVM, PopsMultiple) {
  auto expected = 4;
  fluir::code::ByteCode code{
    .header = {},
    .constants = {3_i8, 3_u8},
    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 0, PUSH, 0, PUSH, 0, MULTIPOP, 4, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_TRUE(uut.viewStack().empty());
}

TEST(TestVM, GetValueReadsFromStackNotConstants) {
  auto expected = 4;
  fluir::code::ByteCode code{
    .header = {},
    .constants = {1_i32},
    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 0, I64_INC, PUSH, 0, GET_VAL, 1, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(2, uut.viewStack().back().asI32());
}

TEST(TestVM, HandlesReserveInstruction) {
  fluir::code::ByteCode code{
    .header = {}, .constants = {4_i32}, .chunks = {fc::Chunk{.name = "main", .code = {RESERVE, 1, PUSH, 0, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(2, uut.viewStack().size());
  EXPECT_TRUE(uut.viewStack().front().empty());
}

TEST(TestVM, HandlesLotsOfConstants) {
  std::int32_t expected = 300;

  fc::ByteCode code{
    .header = {},
    .constants = {[=]() {
      std::vector<fluir::code::Value> values;
      for (std::int32_t i = 0; i <= expected; ++i) {
        values.emplace_back(i);
      }
      return values;
    }()},
    .chunks = {fc::Chunk{.name = "main", .code = {[=]() {
                                           std::vector<std::uint8_t> bytes;
                                           std::int32_t i = 0;
                                           for (; i <= UINT8_MAX; ++i) {
                                             bytes.emplace_back(PUSH);
                                             bytes.emplace_back(static_cast<std::uint8_t>(i));
                                           }
                                           for (; i != expected; ++i) {
                                             bytes.emplace_back(QUAD_PUSH);
                                             bytes.emplace_back(static_cast<std::uint8_t>(0));
                                             bytes.emplace_back(static_cast<std::uint8_t>(0));
                                             bytes.emplace_back(static_cast<std::uint8_t>(i / UINT8_MAX));
                                             bytes.emplace_back(static_cast<std::uint8_t>(i % UINT8_MAX));
                                           }
                                           bytes.emplace_back(EXIT);
                                           return bytes;
                                         }()}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asI32());
}

TEST(TestVM, CompareEqualTrue) {
  fc::ByteCode code{.header = {},
                    .constants = {5_i64, 5_i64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, EQ, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_TRUE(uut.viewStack().back().asBool());
}

TEST(TestVM, CompareEqualFalse) {
  fc::ByteCode code{.header = {},
                    .constants = {5_i64, 6_i64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, EQ, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_FALSE(uut.viewStack().back().asBool());
}

TEST(TestVM, CompareF64LessThan) {
  fc::ByteCode code{.header = {},
                    .constants = {1.0_f64, 2.0_f64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, F64_LT, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_TRUE(uut.viewStack().back().asBool());
}

TEST(TestVM, CompareF64LessThanFalse) {
  fc::ByteCode code{.header = {},
                    .constants = {2.0_f64, 1.0_f64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, F64_LT, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_FALSE(uut.viewStack().back().asBool());
}

TEST(TestVM, CompareF64LessEqual) {
  fc::ByteCode code{.header = {},
                    .constants = {1.0_f64, 1.0_f64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, F64_LE, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_TRUE(uut.viewStack().back().asBool());
}

TEST(TestVM, CompareF64LessEqualFalse) {
  fc::ByteCode code{.header = {},
                    .constants = {2.0_f64, 1.0_f64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, F64_LE, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_FALSE(uut.viewStack().back().asBool());
}

TEST(TestVM, CompareI64LessThan) {
  fc::ByteCode code{.header = {},
                    .constants = {1_i64, 2_i64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_LT, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_TRUE(uut.viewStack().back().asBool());
}

TEST(TestVM, CompareI64LessThanFalse) {
  fc::ByteCode code{.header = {},
                    .constants = {2_i64, 1_i64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_LT, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_FALSE(uut.viewStack().back().asBool());
}

TEST(TestVM, CompareI64LessEqual) {
  fc::ByteCode code{.header = {},
                    .constants = {1_i64, 1_i64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_LE, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_TRUE(uut.viewStack().back().asBool());
}

TEST(TestVM, CompareI64LessEqualFalse) {
  fc::ByteCode code{.header = {},
                    .constants = {2_i64, 1_i64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, I64_LE, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_FALSE(uut.viewStack().back().asBool());
}

TEST(TestVM, CompareU64LessThan) {
  fc::ByteCode code{.header = {},
                    .constants = {1_u64, 2_u64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_LT, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_TRUE(uut.viewStack().back().asBool());
}

TEST(TestVM, CompareU64LessThanFalse) {
  fc::ByteCode code{.header = {},
                    .constants = {2_u64, 1_u64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_LT, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_FALSE(uut.viewStack().back().asBool());
}

TEST(TestVM, CompareU64LessEqual) {
  fc::ByteCode code{.header = {},
                    .constants = {1_u64, 1_u64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_LE, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_TRUE(uut.viewStack().back().asBool());
}

TEST(TestVM, CompareU64LessEqualFalse) {
  fc::ByteCode code{.header = {},
                    .constants = {2_u64, 1_u64},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, U64_LE, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_FALSE(uut.viewStack().back().asBool());
}

TEST(TestVM, NegateTrue) {
  fc::ByteCode code{
    .header = {}, .constants = {TRUE_VALUE}, .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, NOT, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_FALSE(uut.viewStack().back().asBool());
}

TEST(TestVM, NegateFalse) {
  fc::ByteCode code{
    .header = {}, .constants = {FALSE_VALUE}, .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, NOT, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_TRUE(uut.viewStack().back().asBool());
}

TEST(TestVM, HandlesConditionals1) {
  fc::ByteCode code{
    .header = {},
    .constants = {FALSE_VALUE, TRUE_VALUE},
    .chunks = {fc::Chunk{
      .name = "main",
      .code = {PUSH, 0, JUMP_IF_FALSE, 0x0, 0x0, 0x0, 0x7, PUSH, 0x1, JUMP_BY, 0x0, 0x0, 0x0, 0x2, PUSH, 0x0, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_FALSE(uut.viewStack().back().asBool());
}

TEST(TestVM, JumpIfFalseConsumes) {
  fc::ByteCode code{.header = {},
                    .constants = {FALSE_VALUE, TRUE_VALUE},
                    .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, JUMP_IF_FALSE, 0x0, 0x0, 0x0, 0x0, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_TRUE(uut.viewStack().empty());
}

TEST(TestVM, HandlesConditionals2) {
  fc::ByteCode code{
    .header = {},
    .constants = {FALSE_VALUE, TRUE_VALUE},
    .chunks = {fc::Chunk{
      .name = "main",
      .code = {PUSH, 1, JUMP_IF_FALSE, 0x0, 0x0, 0x0, 0x7, PUSH, 0x1, JUMP_BY, 0x0, 0x0, 0x0, 0x2, PUSH, 0x0, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_TRUE(uut.viewStack().back().asBool());
}

TEST(TestVM, FailsIfCannotLoadImportsAtStart) {
  fc::ByteCode code{.header = {},
                    .constants = {},
                    .chunks = {fc::Chunk{.name = "main", .code = {EXIT}}},
                    .imports = {fc::ImportSymbol{.name = "cannot_be_loaded"}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::ERROR, uut.execute(&code));
}

class TestVmLogicalOps : public ::testing::TestWithParam<tuple<fc::Value, fc::Value, fc::Instruction, bool>> { };

TEST_P(TestVmLogicalOps, Test) {
  const auto& [v1, v2, op, expected] = GetParam();
  fc::ByteCode code{
    .header = {}, .constants = {v1, v2}, .chunks = {fc::Chunk{.name = "main", .code = {PUSH, 0, PUSH, 1, op, EXIT}}}};

  fluir::VirtualMachine uut;

  EXPECT_EQ(fluir::ExecResult::SUCCESS, uut.execute(&code));
  EXPECT_EQ(expected, uut.viewStack().back().asBool());
}

INSTANTIATE_TEST_SUITE_P(,
                         TestVmLogicalOps,
                         ::testing::Values(tuple{FALSE_VALUE, FALSE_VALUE, AND, false},
                                           tuple{FALSE_VALUE, TRUE_VALUE, AND, false},
                                           tuple{TRUE_VALUE, FALSE_VALUE, AND, false},
                                           tuple{TRUE_VALUE, TRUE_VALUE, AND, true},
                                           tuple{FALSE_VALUE, FALSE_VALUE, OR, false},
                                           tuple{FALSE_VALUE, TRUE_VALUE, OR, true},
                                           tuple{TRUE_VALUE, FALSE_VALUE, OR, true},
                                           tuple{TRUE_VALUE, TRUE_VALUE, OR, true},
                                           tuple{FALSE_VALUE, FALSE_VALUE, EQ, true},
                                           tuple{FALSE_VALUE, TRUE_VALUE, EQ, false},
                                           tuple{TRUE_VALUE, FALSE_VALUE, EQ, false},
                                           tuple{TRUE_VALUE, TRUE_VALUE, EQ, true}));

// TODO: Tests for error cases
