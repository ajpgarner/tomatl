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
        template<int base>
        void assert_extract_int_string(const std::string_view num_str, std::size_t expected_consumed, const std::string_view expected_str) {
            SCOPED_TRACE(testing::Message() << "num_str = " << num_str);

            std::size_t consumed;
            auto value = NumberParser::extract_int_string(num_str, base, &consumed);
            EXPECT_EQ(consumed, expected_consumed);
            ASSERT_TRUE(value.has_value());
            EXPECT_EQ(value.value(), expected_str);
        }

        void assert_extract_double_string(const std::string_view num_str, std::size_t expected_consumed, const std::string_view expected_str) {
            SCOPED_TRACE(testing::Message() << "num_str = " << num_str);

            std::size_t consumed;
            auto value = NumberParser::extract_double_string(num_str, &consumed);
            EXPECT_EQ(consumed, expected_consumed);
            ASSERT_TRUE(value.has_value());
            EXPECT_EQ(value.value(), expected_str);
        }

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

    TEST(NumberParser, ExtractIntegerString) {
        assert_extract_int_string<10>("1234", 4, "1234");
        assert_extract_int_string<10>("8785 trail", 4, "8785");
        assert_extract_int_string<10>("+4567 trail", 5, "4567");
        assert_extract_int_string<16>("1337c0de trail", 8, "1337c0de");
        assert_extract_int_string<16>("DEADBEEF", 8, "DEADBEEF");
        assert_extract_int_string<10>("-98765 ", 6, "-98765");
        assert_extract_int_string<10>("1_234_567", 9, "1234567");
        assert_extract_int_string<8>("0127_3413", 9, "1273413");
        assert_extract_int_string<2>("001012", 5, "101"); // 2 is not included
    }

    TEST(NumberParser, ExtractDoubleString) {
        // Purely fractional
        assert_extract_double_string("3.1415", 6, "3.1415");
        assert_extract_double_string("+1.0", 4, "1.0");
        assert_extract_double_string("-0.01", 5, "-0.01");

        // Zeros
        assert_extract_double_string("0.0", 3, "0.0");
        assert_extract_double_string("+0.0", 4, "0.0");
        assert_extract_double_string("-0.0", 4, "-0.0");

        // Exponent only (no decimal)
        assert_extract_double_string("5e+22", 5, "5e+22");
        assert_extract_double_string("1e06", 4, "1e06");
        assert_extract_double_string("-2E-2", 5, "-2E-2");
        assert_extract_double_string("+1e+06", 6, "1e+06");

        // Fractional and exponent
        assert_extract_double_string("6.626e-34", 9, "6.626e-34");

        // Underscores (integer, fractional and exponent parts)
        assert_extract_double_string("224_617.445_991_228", 19, "224617.445991228");
        assert_extract_double_string("1e1_0", 5, "1e10");
        assert_extract_double_string("9_224.5e+1_0", 12, "9224.5e+10");

        // Special values
        assert_extract_double_string("inf", 3, "inf");
        assert_extract_double_string("+inf", 4, "inf");
        assert_extract_double_string("-inf", 4, "-inf");
        assert_extract_double_string("nan", 3, "nan");
        assert_extract_double_string("+nan", 4, "nan");
        assert_extract_double_string("-nan", 4, "-nan");

        // Trailing content
        assert_extract_double_string("3.1415 trail", 6, "3.1415");
        assert_extract_double_string("-2E-2, 1.0", 5, "-2E-2");
        assert_extract_double_string("1.5]", 3, "1.5");
        assert_extract_double_string("2.5# Some comment", 3, "2.5");
        assert_extract_double_string("-inf trail", 4, "-inf");
        assert_extract_double_string("+1_0.2_5e-0_3 trail", 13, "10.25e-03");
    }

    TEST(NumberParser, ParseInt) {
        assert_parse_int("1234", 4, 1234);
        assert_parse_int("8785 trail", 4, 8785);
        assert_parse_int("+4567 trail", 5, 4567);
        assert_parse_int("0x1337c0de trail", 10, 0x1337c0de);
        assert_parse_int("0xDEADBEEF", 10, 0xDEADBEEF);
        assert_parse_int("-98765 ", 6, -98765);
        assert_parse_int("1_234_567", 9, 1234567);
        assert_parse_int("0o0127_3413", 11, 01273413); // NB: octal
        assert_parse_int("0b001012", 7, 0b101); // 2 is not included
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
        assert_parse<std::int64_t>("1234", 4, 1234);
        assert_parse<std::int64_t>("8785 trail", 4, 8785);
        assert_parse<std::int64_t>("+4567 trail", 5, 4567);
        assert_parse<std::int64_t>("0x1337c0de trail", 10, 0x1337c0de);
        assert_parse<std::int64_t>("0xDEADBEEF", 10, 0xDEADBEEF);
        assert_parse<std::int64_t>("-98765 ", 6, -98765);
        assert_parse<std::int64_t>("1_234_567", 9, 1234567);
        assert_parse<std::int64_t>("0o0127_3413", 11, 01273413); // NB: octal
        assert_parse<std::int64_t>("0b001012", 7, 0b101); // 2 is not included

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