/**
 * @file test_number_parser.cpp
 * @brief Unit tests for number parser.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 30/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

#include <gtest/gtest.h>

import std;
import tomatl;

namespace TOMatL::Tests {

    namespace {
        void assert_parse_int(const std::string_view num_str, std::size_t expected_consumed, const std::int64_t expected_value) {
            SCOPED_TRACE(testing::Message() << "num_str = " << num_str);

            std::size_t consumed;
            const auto value = NumberParser::parse_int(num_str, &consumed);
            EXPECT_EQ(consumed, expected_consumed);
            ASSERT_TRUE(value.has_value());
            EXPECT_EQ(value.value(), expected_value);
        }

        void assert_parse_double(const std::string_view num_str, std::size_t expected_consumed, const double expected_value) {
            SCOPED_TRACE(testing::Message() << "num_str = " << num_str);

            std::size_t consumed;
            const auto value = NumberParser::parse_double(num_str, &consumed);
            EXPECT_EQ(consumed, expected_consumed);
            ASSERT_TRUE(value.has_value());
            if (std::isnan(expected_value)) {
                EXPECT_TRUE(std::isnan(value.value()));
            } else {
                EXPECT_EQ(value.value(), expected_value);
            }
            EXPECT_EQ(std::signbit(value.value()), std::signbit(expected_value));
        }

        template<typename target_t>
        void assert_parse(const std::string_view num_str, const std::size_t expected_consumed, const target_t expected_value) {
            SCOPED_TRACE(testing::Message() << "num_str = " << num_str);

            std::size_t consumed;
            const auto value = NumberParser::operator()(num_str, &consumed);
            EXPECT_EQ(consumed, expected_consumed);
            auto * value_ptr = get_if<target_t>(&value);
            ASSERT_NE(value_ptr, nullptr);

            if (std::is_same_v<target_t, double> && std::isnan(expected_value)) {
                EXPECT_TRUE(std::isnan(*value_ptr));
            } else {
                EXPECT_EQ(*value_ptr, expected_value);
            }
            EXPECT_EQ(std::signbit(*value_ptr), std::signbit(expected_value));
        }


    }

    TEST(NumberParser, ParseInt) {
        // Zeros
        assert_parse_int("0", 1, 0);
        assert_parse_int("+0", 2, 0);
        assert_parse_int("-0", 2, 0);
        assert_parse_int("0x0000_0000", 11, 0);

        assert_parse_int("1234", 4, 1234);
        assert_parse_int("8785 trail", 4, 8785);
        assert_parse_int("+4567 trail", 5, 4567);
        assert_parse_int("0x1337c0de trail", 10, 0x1337c0de);
        assert_parse_int("0xDEADBEEF", 10, 0xDEADBEEF);
        assert_parse_int("-98765 ", 6, -98765);
        assert_parse_int("1_234_567", 9, 1234567);
        assert_parse_int("0o0127_3413", 11, 01273413); // NB: octal
        assert_parse_int("0o0000_0001", 11, 1);
        assert_parse_int("0x0_7", 5, 7);
        assert_parse_int("0b001012", 7, 0b101); // 2 is not included

        // Close to, and at, overflow
        assert_parse_int("0x7fffffffffffffff trail", 18, 0x7fffffffffffffff);
        assert_parse_int("0o777777777777777777777, 1", 23, 0777777777777777777777); // NB: octal
        EXPECT_FALSE(NumberParser::parse_int("0x8000000000000000").has_value());
        assert_parse_int("0x1\xc3\xa9", 3, 1); // Tailing chars not part of number!

        // Invalid
        EXPECT_FALSE(NumberParser::parse_int("1_").has_value());
        EXPECT_FALSE(NumberParser::parse_int("1_000_").has_value());
        EXPECT_FALSE(NumberParser::parse_int("1__23").has_value());
        EXPECT_FALSE(NumberParser::parse_int("_10").has_value());

    }

    TEST(NumberParser, ParseDouble) {
        // Helpers
        constexpr double inf = std::numeric_limits<double>::infinity();
        constexpr double nan = std::numeric_limits<double>::quiet_NaN();

        // Purely fractional
        assert_parse_double("3.1415", 6, 3.1415);
        assert_parse_double("+1.0", 4, 1.0);
        assert_parse_double("-0.01", 5, -0.01);

        // Zeros (including signs)
        assert_parse_double("0", 1, 0);
        assert_parse_double("+0", 2, 0);
        assert_parse_double("-0", 2, -0.0);
        assert_parse_double("0.0", 3, 0.0);
        assert_parse_double("+0.0", 4, 0.0);
        assert_parse_double("-0.0", 4, -0.0);

        // Exponent only (no decimal)
        assert_parse_double("5e+22", 5, 5e+22);
        assert_parse_double("1e06", 4, 1e06);
        assert_parse_double("-2E-2", 5, -2E-2);
        assert_parse_double("+1e+06", 6, 1e+06);

        // Fractional and exponent
        assert_parse_double("6.626e-34", 9, 6.626e-34);

        // Underscores (integer, fractional and exponent parts)
        assert_parse_double("224_617.445_991_228", 19, 224617.445991228);
        assert_parse_double("1e1_0", 5, 1e10);
        assert_parse_double("9_224.5e+1_0", 12, 9224.5e+10);

        // Special values
        assert_parse_double("inf", 3, inf);
        assert_parse_double("+inf", 4, inf);
        assert_parse_double("-inf", 4, -inf);
        assert_parse_double("nan", 3, nan);
        assert_parse_double("+nan", 4, nan);
        assert_parse_double("-nan", 4, -nan);

        // Trailing content
        assert_parse_double("3.1415 trail", 6, 3.1415);
        assert_parse_double("-2E-2, 1.0", 5, -2E-2);
        assert_parse_double("1.5]", 3, 1.5);
        assert_parse_double("2.5# comment", 3, 2.5);
        assert_parse_double("-inf trail", 4, -inf);
        assert_parse_double("+1_0.2_5e-0_3 trail", 13, 10.25e-03);
    }

    TEST(NumberParser, ParseBool) {
        std::size_t true_read = 0;
        const auto true_val = NumberParser::parse_bool("true", &true_read);
        ASSERT_TRUE(true_val.has_value());
        EXPECT_TRUE(true_val.value());
        EXPECT_EQ(true_read, 4);

        std::size_t false_read = 0;
        const auto false_val = NumberParser::parse_bool("false", &false_read);
        ASSERT_TRUE(false_val.has_value());
        EXPECT_FALSE(false_val.value());
        EXPECT_EQ(false_read, 5);
    }

    TEST(NumberParser, Parse) {

        // Helpers
        constexpr double inf = std::numeric_limits<double>::infinity();
        constexpr double nan = std::numeric_limits<double>::quiet_NaN();

        // Integers
        assert_parse<std::int64_t>("0", 1, 0);
        assert_parse<std::int64_t>("+0", 2, 0);
        assert_parse<std::int64_t>("-0", 2, 0);
        assert_parse<std::int64_t>("0x0000_0000", 11, 0);
        assert_parse<std::int64_t>("1234", 4, 1234);
        assert_parse<std::int64_t>("8785 trail", 4, 8785);
        assert_parse<std::int64_t>("+4567 trail", 5, 4567);
        assert_parse<std::int64_t>("0x1337c0de trail", 10, 0x1337c0de);
        assert_parse<std::int64_t>("0xDEADBEEF", 10, 0xDEADBEEF);
        assert_parse<std::int64_t>("-98765 ", 6, -98765);
        assert_parse<std::int64_t>("1_234_567", 9, 1234567);
        assert_parse<std::int64_t>("0o0127_3413", 11, 01273413); // NB: octal
        assert_parse<std::int64_t>("0o0000_0001", 11, 1);
        assert_parse<std::int64_t>("0x0_7", 5, 7);
        assert_parse<std::int64_t>("0b001012", 7, 0b101); // 2 is not included

        // Close to, and at, overflow
        assert_parse<std::int64_t>("0x7fffffffffffffff trail", 18, 0x7fffffffffffffff);
        assert_parse<std::int64_t>("0o777777777777777777777, 1", 23, 0777777777777777777777); // NB: octal
        EXPECT_TRUE(std::holds_alternative<NumberParser::DidNotParse>(NumberParser::operator()("0x8000000000000000")));
        assert_parse<std::int64_t>("0x1\xc3\xa9", 3, 1); // Tailing chars not part of number!

        // Invalid ints
        EXPECT_TRUE(std::holds_alternative<NumberParser::DidNotParse>(NumberParser::operator()("1_")));
        EXPECT_TRUE(std::holds_alternative<NumberParser::DidNotParse>(NumberParser::operator()("1_000_")));
        EXPECT_TRUE(std::holds_alternative<NumberParser::DidNotParse>(NumberParser::operator()("1__23")));
        EXPECT_TRUE(std::holds_alternative<NumberParser::DidNotParse>(NumberParser::operator()("_10")));

        // Booleans
        assert_parse<bool>("true", 4,  true);
        assert_parse<bool>("false", 5,  false);

        // Purely fractional
        assert_parse<double>("3.1415", 6, 3.1415);
        assert_parse<double>("+1.0", 4, 1.0);
        assert_parse<double>("-0.01", 5, -0.01);

        // Zeros (including signs)
        assert_parse<double>("0.0", 3, 0.0);
        assert_parse<double>("+0.0", 4, 0.0);
        assert_parse<double>("-0.0", 4, -0.0);

        // Exponent only (no decimal)
        assert_parse<double>("5e+22", 5, 5e+22);
        assert_parse<double>("1e06", 4, 1e06);
        assert_parse<double>("-2E-2", 5, -2E-2);
        assert_parse<double>("+1e+06", 6, 1e+06);

        // Fractional and exponent
        assert_parse<double>("6.626e-34", 9, 6.626e-34);

        // Underscores (integer, fractional and exponent parts)
        assert_parse<double>("224_617.445_991_228", 19, 224617.445991228);
        assert_parse<double>("1e1_0", 5, 1e10);
        assert_parse<double>("9_224.5e+1_0", 12, 9224.5e+10);

        // Special values
        assert_parse<double>("inf", 3, inf);
        assert_parse<double>("+inf", 4, inf);
        assert_parse<double>("-inf", 4, -inf);
        assert_parse<double>("nan", 3, nan);
        assert_parse<double>("+nan", 4, nan);
        assert_parse<double>("-nan", 4, -nan);

        // Trailing content
        assert_parse<double>("3.1415 trail", 6, 3.1415);
        assert_parse<double>("-2E-2, 1.0", 5, -2E-2);
        assert_parse<double>("1.5]", 3, 1.5);
        assert_parse<double>("2.5# comment", 3, 2.5);
        assert_parse<double>("-inf trail", 4, -inf);
        assert_parse<double>("+1_0.2_5e-0_3 trail", 13, 10.25e-03);
    }


}