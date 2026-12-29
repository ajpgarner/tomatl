/**
 * @file test_toml_parser.cpp
 * @brief Unit tests for TOML parser
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 22/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */


#include <gtest/gtest.h>

#include "utils/datetime_test_utils.h"

import std;
import tomatl;

namespace TOMatL::Tests {

    TEST(Parser, Unescape) {
        EXPECT_EQ(Parser::unescape("long\\tescaped\\tstring", 0), "long\tescaped\tstring");
        EXPECT_EQ(Parser::unescape("\\nescaped\\nstring", 0), "\nescaped\nstring");
        EXPECT_EQ(Parser::unescape("escaped\\bstring\\b", 0), "escaped\bstring\b");
        EXPECT_EQ(Parser::unescape("escaped\\fstring\\eEscape", 0), "escaped\fstring\x1b" "Escape");
        EXPECT_EQ(Parser::unescape("escaped\\r\\nstring", 0), "escaped\r\nstring");
        EXPECT_EQ(Parser::unescape("the \\\"hello\\\" world", 0), "the \"hello\" world");
        EXPECT_EQ(Parser::unescape("a \\\\ b", 0), "a \\ b");
        EXPECT_EQ(Parser::unescape("a \\\\ b", 0), "a \\ b");
        EXPECT_EQ(Parser::unescape("caf\\xe9 latte", 0), "caf\xc3\xa9 latte");
        EXPECT_EQ(Parser::unescape("Kaffee \\u20ac5", 0), "Kaffee \xe2\x82\xac" "5");
        EXPECT_EQ(Parser::unescape("smile \\U0001f600!", 0), "smile \xf0\x9f\x98\x80!");
        EXPECT_EQ(Parser::unescape("All\\u00f4 monde!", 0), "All\xc3\xb4 monde!");
        EXPECT_EQ(Parser::unescape("All\xc3\xb4 monde!", 0), "All\xc3\xb4 monde!");
    }

    TEST(Parser, ReadNextKeyPlain) {
        constexpr std::string_view str1 = "hello world"; // hello world
        auto [key1_parsed, key1_next] = Parser::read_next_key(str1, 0);
        EXPECT_EQ(key1_parsed, "hello");
        EXPECT_EQ(str1.substr(key1_next), " world");
    }
    TEST(Parser, ReadNextKeyQuoted) {

        constexpr std::string_view str1 = "\"hello world\""; // "hello world"
        auto [key1_parsed, key1_next] = Parser::read_next_key(str1, 0);
        EXPECT_EQ(key1_parsed, "hello world");
        EXPECT_EQ(str1.substr(key1_next), "");

        constexpr std::string_view str2 = "\"hello world\" extra"; // "hello world" extra
        auto [key2_parsed, key2_next] = Parser::read_next_key(str2, 0);
        EXPECT_EQ(key2_parsed, "hello world");
        EXPECT_EQ(str2.substr(key2_next), " extra");

        constexpr std::string_view str3 = "\"hello\\tworld\"";
        auto [key3_parsed, key3_next] = Parser::read_next_key(str3, 0);
        EXPECT_EQ(key3_parsed, "hello\tworld");
        EXPECT_EQ(str3.substr(key3_next), "");

        constexpr std::string_view str4 = "\"All\\u00f4 monde!\".fr";
        auto [key4_parsed, key4_next] = Parser::read_next_key(str4, 0);
        EXPECT_EQ(key4_parsed, "All\xc3\xb4 monde!");
        EXPECT_EQ(str4.substr(key4_next), ".fr");
    }

    TEST(Parser, ReadNextKeyLiteral) {
        constexpr std::string_view str1 = "'hello \"world\"'"; // 'hello "world"'
        auto [key1_parsed, key1_next] = Parser::read_next_key(str1, 0);
        EXPECT_EQ(key1_parsed, "hello \"world\"");
        EXPECT_EQ(str1.substr(key1_next), "");

        constexpr std::string_view str2 = "'hello \"world\"' trailing"; // 'hello "world"' trailing
        auto [key2_parsed, key2_next] = Parser::read_next_key(str2, 0);
        EXPECT_EQ(key2_parsed, "hello \"world\"");
        EXPECT_EQ(str2.substr(key2_next), " trailing");
    }


    TEST(Parser, ExtractIntegerString) {

        auto [result1, len1] = Parser::extract_integer_string("1234", 10);
        EXPECT_EQ(result1, "1234");
        EXPECT_EQ(len1, 4);

        auto [result2, len2] = Parser::extract_integer_string("8785 trail", 10);
        EXPECT_EQ(result2, "8785");
        EXPECT_EQ(len2, 4);

        auto [result3, len3] = Parser::extract_integer_string("+4567 trail", 10);
        EXPECT_EQ(result3, "4567");
        EXPECT_EQ(len3, 5);

        auto [result4, len4] = Parser::extract_integer_string("1337c0de trail", 16);
        EXPECT_EQ(result4, "1337c0de");
        EXPECT_EQ(len4, 8);

        auto [result5, len5] = Parser::extract_integer_string("DEADBEEF", 16);
        EXPECT_EQ(result5, "DEADBEEF");
        EXPECT_EQ(len5, 8);

        auto [result6, len6] = Parser::extract_integer_string("-98765 ", 10);
        EXPECT_EQ(result6, "-98765");
        EXPECT_EQ(len6, 6);

        auto [result7, len7] = Parser::extract_integer_string("1_234_567", 10);
        EXPECT_EQ(result7, "1234567");
        EXPECT_EQ(len7, 9);

        auto [result8, len8] = Parser::extract_integer_string("0127_3413", 8);
        EXPECT_EQ(result8, "01273413");
        EXPECT_EQ(len8, 9);

        auto [result9, len9] = Parser::extract_integer_string("001012", 2);
        EXPECT_EQ(result9, "00101");// 2 is not part of it
        EXPECT_EQ(len9, 5);
    }



    TEST(Parser, ParseStrings) {
        using namespace std::string_literals;
        auto source = R"(v1 = "singular string...\twith unescaping"
v2 = 'Here is a raw string'
v3 = """
Multiline string,
continues to next line"""
v4 = '''
Multiline literal // string
Also continues...'''
v5 = """
This multiline string contains "quotes"
but does not end until I say "so""""
v6 = '''
Likewise a 'literal' string has 'quotes''''
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.subtable_count(), 0);
        EXPECT_EQ(result.subtable_array_count(), 0);
        EXPECT_EQ(result.value_entry_count(), 6);

        EXPECT_EQ(result.get<std::string>("v1"), "singular string...\twith unescaping");
        EXPECT_EQ(result.get<std::string>("v2"), "Here is a raw string");
        EXPECT_EQ(result.get<std::string>("v3"), "Multiline string,\ncontinues to next line");
        EXPECT_EQ(result.get<std::string>("v4"), "Multiline literal // string\nAlso continues...");
        EXPECT_EQ(result.get<std::string>("v5"), "This multiline string contains \"quotes\"\nbut does not end until I say \"so\"");
        EXPECT_EQ(result.get<std::string>("v6"), "Likewise a 'literal' string has 'quotes'");
    }

    TEST(Parser, ParseStringEscapedNewline) {
        using namespace std::string_literals;
        auto source = R"(
str = """
The quick brown \



  fox jumps over \
    the lazy dog."""
str2 = """
The end.\
"""
)"; // NB: Deliberate whitespace in 'empty lines'

        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.subtable_count(), 0);
        EXPECT_EQ(result.subtable_array_count(), 0);
        EXPECT_EQ(result.value_entry_count(), 2);

        EXPECT_EQ(result.get<std::string>("str"), "The quick brown fox jumps over the lazy dog.");
        EXPECT_EQ(result.get<std::string>("str2"), "The end.");

    }

    TEST(Parser, ParseBool) {
        auto source = R"(v1 = true
v2 = false
v3 = "true"
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.subtable_count(), 0);
        EXPECT_EQ(result.subtable_array_count(), 0);
        EXPECT_EQ(result.value_entry_count(), 3);

        EXPECT_EQ(result.get<bool>("v1"), true);
        EXPECT_EQ(result.get<bool>("v2"), false);
        EXPECT_EQ(result.get<std::string>("v3"), "true"); // i.e. not a bool
    }

    TEST(Parser, ParseInteger) {
        auto source = R"(v1 = 1234
v2 = +4567
v3 = -9876
v4 = 1_337
v5 = 0xdeadbeef
v6 = 0x1337C0DE
v7 = 0o1234_5670
v8 = 0b00100010
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.subtable_count(), 0);
        EXPECT_EQ(result.subtable_array_count(), 0);
        EXPECT_EQ(result.value_entry_count(), 8);

        EXPECT_EQ(result.get<std::int64_t>("v1"), 1234);
        EXPECT_EQ(result.get<std::int64_t>("v2"), 4567);
        EXPECT_EQ(result.get<std::int64_t>("v3"), -9876);
        EXPECT_EQ(result.get<std::int64_t>("v4"), 1337);
        EXPECT_EQ(result.get<std::int64_t>("v5"), 0xdeadbeef);
        EXPECT_EQ(result.get<std::int64_t>("v6"), 0x1337c0de);
        EXPECT_EQ(result.get<std::int64_t>("v7"), 0x29CBB8); //  0o1234_5670
        EXPECT_EQ(result.get<std::int64_t>("v8"), 0x22); //  0b00100010
    }

// Needs <cmath> and <limits>

    TEST(Parser, ParseDoubleSpecial) {
        auto source = R"(v1 = inf
v2 = +inf
v3 = -inf
v4 = nan
v5 = +nan
v6 = -nan
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.subtable_count(), 0);
        EXPECT_EQ(result.subtable_array_count(), 0);
        EXPECT_EQ(result.value_entry_count(), 6);

        EXPECT_EQ(result.get<double>("v1"), std::numeric_limits<double>::infinity());
        EXPECT_EQ(result.get<double>("v2"), std::numeric_limits<double>::infinity());
        EXPECT_EQ(result.get<double>("v3"), -std::numeric_limits<double>::infinity());
        EXPECT_TRUE(std::isnan(result.get<double>("v4")));
        EXPECT_FALSE(std::signbit(result.get<double>("v4")));
        EXPECT_TRUE(std::isnan(result.get<double>("v5")));
        EXPECT_FALSE(std::signbit(result.get<double>("v5")));
        EXPECT_TRUE(std::isnan(result.get<double>("v6")));
        EXPECT_TRUE(std::signbit(result.get<double>("v6")));
    }

    TEST(Parser, ParseDoubleFractional) {
        auto source = R"(v1 = 1.0
v2 = +1.0
v3 = -1.0
v4 = 3.1415
v5 = -0.01
v6 = 10.0
v7 = 1.000
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.subtable_count(), 0);
        EXPECT_EQ(result.subtable_array_count(), 0);
        EXPECT_EQ(result.value_entry_count(), 7);

        EXPECT_EQ(result.get<double>("v1"), 1.0);
        EXPECT_EQ(result.get<double>("v2"), 1.0);
        EXPECT_EQ(result.get<double>("v3"), -1.0);
        EXPECT_EQ(result.get<double>("v4"), 3.1415);
        EXPECT_EQ(result.get<double>("v5"), -0.01);
        EXPECT_EQ(result.get<double>("v6"), 10.0);
        EXPECT_EQ(result.get<double>("v7"), 1.0);
    }

    TEST(Parser, ParseDoubleZeros) {
        auto source = R"(v1 = 0.0
v2 = +0.0
v3 = -0.0
v4 = 0e0
v5 = -0e0
v6 = 0.0e-10
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.subtable_count(), 0);
        EXPECT_EQ(result.subtable_array_count(), 0);
        EXPECT_EQ(result.value_entry_count(), 6);

        // NB: Also checkign sign
        EXPECT_EQ(result.get<double>("v1"), 0.0);
        EXPECT_FALSE(std::signbit(result.get<double>("v1")));
        EXPECT_EQ(result.get<double>("v2"), 0.0);
        EXPECT_FALSE(std::signbit(result.get<double>("v2")));
        EXPECT_EQ(result.get<double>("v3"), 0.0);
        EXPECT_TRUE(std::signbit(result.get<double>("v3")));
        EXPECT_EQ(result.get<double>("v4"), 0.0);
        EXPECT_FALSE(std::signbit(result.get<double>("v4")));
        EXPECT_EQ(result.get<double>("v5"), 0.0);
        EXPECT_TRUE(std::signbit(result.get<double>("v5")));
        EXPECT_EQ(result.get<double>("v6"), 0.0);
        EXPECT_FALSE(std::signbit(result.get<double>("v6")));
    }

    TEST(Parser, ParseDoubleExponent) {
        auto source = R"(v1 = 5e22
v2 = 5E22
v3 = 5e+22
v4 = 5E-22
v5 = -2E-2
v6 = +1e6
v7 = 6.626e-34
v8 = 1e06
v9 = 1e-007
v10 = 1e00
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.subtable_count(), 0);
        EXPECT_EQ(result.subtable_array_count(), 0);
        EXPECT_EQ(result.value_entry_count(), 10);

        EXPECT_EQ(result.get<double>("v1"), 5e22);
        EXPECT_EQ(result.get<double>("v2"), 5e22);
        EXPECT_EQ(result.get<double>("v3"), 5e22);
        EXPECT_EQ(result.get<double>("v4"), 5e-22);
        EXPECT_EQ(result.get<double>("v5"), -0.02);
        EXPECT_EQ(result.get<double>("v6"), 1e6);
        EXPECT_EQ(result.get<double>("v7"), 6.626e-34);
        EXPECT_EQ(result.get<double>("v8"), 1e6);
        EXPECT_EQ(result.get<double>("v9"), 1e-7);
        EXPECT_EQ(result.get<double>("v10"), 1.0);
    }

    TEST(Parser, ParseDoubleUnderscores) {
        auto source = R"(v1 = 1_000.0
v2 = 224_617.445_991_228
v3 = 1_2_3.4_5_6
v4 = 1e1_0
v5 = -9_876.543_21e-1_2
v6 = 1e0_5
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.subtable_count(), 0);
        EXPECT_EQ(result.subtable_array_count(), 0);
        EXPECT_EQ(result.value_entry_count(), 6);

        EXPECT_EQ(result.get<double>("v1"), 1000.0);
        EXPECT_EQ(result.get<double>("v2"), 224617.445991228);
        EXPECT_EQ(result.get<double>("v3"), 123.456);
        EXPECT_EQ(result.get<double>("v4"), 1e10);
        EXPECT_EQ(result.get<double>("v5"), -9876.54321e-12);
        EXPECT_EQ(result.get<double>("v6"), 1e5);
    }

    TEST(Parser, ParseDatesAndTimes) {
        auto source = R"(
v1 = 1999-01-23
v2 = 10:23:45
v3 = 10:50
v4 = 09:12:34.2456
v5 = 2026-12-28T20:21:01
v6 = 2020-11-28T20:21:01Z
v7 = 2021-10-28T20:21:01-10:00
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.subtable_count(), 0);
        EXPECT_EQ(result.subtable_array_count(), 0);
        EXPECT_EQ(result.value_entry_count(), 7);

        auto& v1 = result.get<Date>("v1");
        validate_date(v1, 1999, 1, 23);

        auto& v2 = result.get<Time>("v2");
        validate_time(v2, 10, 23, 45, 0);

        auto& v3 = result.get<Time>("v3");
        validate_time(v3, 10, 50, 0, 0);

        auto& v4 = result.get<Time>("v4");
        validate_time(v4, 9, 12, 34, 245); // truncated 6

        auto& v5 = result.get<DateTime>("v5");
        validate_datetime(v5, 2026, 12, 28, 20, 21, 01, 0);

        auto& v6 = result.get<OffsetDateTime>("v6");
        validate_datetime(v6.date_time, 2020, 11, 28, 20, 21, 01, 0);

        auto& v7 = result.get<OffsetDateTime>("v7");
        validate_datetime(v7.date_time, 2021, 10, 28, 20, 21, 01, 0);
    }

    TEST(Parser, IgnoreComments) {
        auto source = R"(# Ignore this comment
hello = "world" # This comment is also ignored
second = "value"
ml_third = """ # Not a comment
Even after terminus""" # But this is.
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;
        EXPECT_EQ(result.subtable_count(), 0);
        EXPECT_EQ(result.subtable_array_count(), 0);
        ASSERT_EQ(result.value_entry_count(), 3);

        auto v1 = result.get<std::string>("hello");
        EXPECT_EQ(v1, "world");

        auto v2 = result.get<std::string>("second");
        EXPECT_EQ(v2, "value");

        auto v3 = result.get<std::string>("ml_third");
        auto expected_v3 = " # Not a comment\nEven after terminus";
        EXPECT_EQ(v3, expected_v3);
    }

    TEST(Parser, Subtables) {
        auto source = R"( # Main table
a = "hello"
b.x = "world"
[c]
y = "cheesecake"
[c.d]
z = "even deeper"
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.value_entry_count(), 1); // a
        EXPECT_EQ(result.subtable_count(), 2); // b and c
        EXPECT_EQ(result.subtable_array_count(), 0);

        EXPECT_EQ(result.get<std::string>("a"), "hello");
        auto& tableB = result.get<Table>("b");
        EXPECT_EQ(tableB.value_entry_count(), 1); // x
        EXPECT_EQ(tableB.subtable_count(), 0);
        EXPECT_EQ(tableB.subtable_array_count(), 0);
        EXPECT_EQ(tableB.get<std::string>("x"), "world");

        auto& tableC = result.get<Table>("c");
        EXPECT_EQ(tableC.value_entry_count(), 1); // y
        EXPECT_EQ(tableC.subtable_count(), 1); // d
        EXPECT_EQ(tableC.subtable_array_count(), 0);

        EXPECT_EQ(tableC.get<std::string>("y"), "cheesecake");

        auto& tableD = tableC.get<Table>("d");
        EXPECT_EQ(tableD.get<std::string>("z"), "even deeper");
    }

    TEST(Parser, SubtableArraysDirect) {
        auto source = R"(
[[arr]]
x = "first"
[[arr]]
x = "once more"
[arr.y]
z = "hello world"
[[arr]]
x = "third time"
[[arr.y]]
z = "nested array"
[[arr.y]]
z = "also nesting"
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.value_entry_count(), 0);
        EXPECT_EQ(result.subtable_count(), 0);
        EXPECT_EQ(result.subtable_array_count(), 1);

        auto& st_array = result.get<TableArray>("arr");
        EXPECT_FALSE(st_array.empty());
        ASSERT_EQ(st_array.size(), 3);

        auto& t1 = st_array[0];
        EXPECT_EQ(t1.value_entry_count(), 1);
        EXPECT_EQ(t1.subtable_count(), 0);
        EXPECT_EQ(t1.subtable_array_count(), 0);
        EXPECT_EQ(t1.get<std::string>("x"), "first");

        auto& t2 = st_array[1];
        EXPECT_EQ(t2.value_entry_count(), 1);
        EXPECT_EQ(t2.subtable_count(), 1);
        EXPECT_EQ(t2.subtable_array_count(), 0);
        EXPECT_EQ(t2.get<std::string>("x"), "once more");

        auto& t2_y = t2.get<Table>("y");
        EXPECT_EQ(t2_y.value_entry_count(), 1);
        EXPECT_EQ(t2_y.subtable_count(), 0);
        EXPECT_EQ(t2_y.subtable_array_count(), 0);
        EXPECT_EQ(t2_y.get<std::string>("z"), "hello world");

        auto& t3 = st_array[2];
        EXPECT_EQ(t3.value_entry_count(), 1);
        EXPECT_EQ(t3.subtable_count(), 0);
        EXPECT_EQ(t3.subtable_array_count(), 1);
        EXPECT_EQ(t3.get<std::string>("x"), "third time");

        auto& t3_y = t3.get<TableArray>("y");
        EXPECT_FALSE(t3_y.empty());
        EXPECT_EQ(t3_y.size(), 2);

        auto& t3_y1 = t3_y[0];
        EXPECT_EQ(t3_y1.value_entry_count(), 1);
        EXPECT_EQ(t3_y1.subtable_count(), 0);
        EXPECT_EQ(t3_y1.subtable_array_count(), 0);
        EXPECT_EQ(t3_y1.get<std::string>("z"), "nested array");

        auto& t3_y2 = t3_y[1];
        EXPECT_EQ(t3_y2.value_entry_count(), 1);
        EXPECT_EQ(t3_y2.subtable_count(), 0);
        EXPECT_EQ(t3_y2.subtable_array_count(), 0);
        EXPECT_EQ(t3_y2.get<std::string>("z"), "also nesting");
    }

    TEST(Parser, SubtableHeaderWhitespace) {
        auto source = R"(
[ a ]
x = 1
[ b . "c" ]
x = 2
[[ d ]]
x = 3
[[ d ]]
x = 4
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.value_entry_count(), 0);
        EXPECT_EQ(result.subtable_count(), 2); // a and b
        EXPECT_EQ(result.subtable_array_count(), 1); // d

        EXPECT_EQ(result.get<Table>("a").get<std::int64_t>("x"), 1);
        EXPECT_EQ(result.get<Table>("b").get<Table>("c").get<std::int64_t>("x"), 2);

        auto& array = result.get<TableArray>("d");
        ASSERT_EQ(array.size(), 2);
        EXPECT_EQ(array[0].get<std::int64_t>("x"), 3);
        EXPECT_EQ(array[1].get<std::int64_t>("x"), 4);
    }

    TEST(Parser, SubtableEmptyKeys) {
        // Surprisingly valid by TOML 1.1:

        auto source = R"(
["".'']
x = 1337
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;
        auto& child = result.get<Table>("");
        auto& grandchild = child.get<Table>("");
        EXPECT_EQ(grandchild.get<std::int64_t>("x"), 1337);
    }

    TEST(Parser, InlineArraysPlain) {
        auto source = R"(
a = [1, "hello\tworld", true, 2.3, 'literal']
b_empty = []
)";

        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        ASSERT_EQ(result.value_entry_count(), 2);
        auto& array = result.get<AnyVector>("a");
        ASSERT_EQ(array.size(), 5);
        EXPECT_FALSE(array.empty());
        EXPECT_EQ(array.at<std::int64_t>(0), 1);
        EXPECT_EQ(array.at<std::string>(1), "hello\tworld");
        EXPECT_EQ(array.at<bool>(2), true);
        EXPECT_EQ(array.at<double>(3), 2.3);
        EXPECT_EQ(array.at<std::string>(4), "literal");

        auto& empty_array = result.get<AnyVector>("b_empty");
        EXPECT_EQ(empty_array.size(), 0);
        EXPECT_TRUE(empty_array.empty());
    }

    TEST(Parser, InlineArraysMultiLine) {
        auto source = R"(
split = [
"leading", 134,
123 # comment!
,
# empty line
"values"

, 10.2
])";

        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        ASSERT_EQ(result.value_entry_count(), 1);
        auto& array = result.get<AnyVector>("split");
        ASSERT_EQ(array.size(), 5);
        EXPECT_EQ(array.at<std::string>(0), "leading");
        EXPECT_EQ(array.at<std::int64_t>(1), 134);
        EXPECT_EQ(array.at<std::int64_t>(2), 123);
        EXPECT_EQ(array.at<std::string>(3), "values");
        EXPECT_EQ(array.at<double>(4), 10.2);
    }

    TEST(Parser, InlineArraysNested) {
        auto source = R"(
nest = [[1], [2, 3], "cake"]
ml_nest = [
    "hello", # ignore this comment
    [5, 6, 7]
] # the end
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.value_entry_count(), 2);
        auto& nest = result.get<AnyVector>("nest");
        EXPECT_EQ(nest.size(), 3);
        auto& nest_1 = nest.at<AnyVector>(0);
        EXPECT_EQ(nest_1.size(), 1);
        EXPECT_EQ(nest_1.at<std::int64_t>(0), 1);
        auto& nest_2 = nest.at<AnyVector>(1);
        EXPECT_EQ(nest_2.size(), 2);
        EXPECT_EQ(nest_2.at<std::int64_t>(0), 2);
        EXPECT_EQ(nest_2.at<std::int64_t>(1), 3);
        EXPECT_EQ(nest.at<std::string>(2), "cake");

        auto& ml_nest = result.get<AnyVector>("ml_nest");
        EXPECT_EQ(ml_nest.size(), 2);
        EXPECT_EQ(ml_nest.at<std::string>(0), "hello");
        auto& ml_nest2 = ml_nest.at<AnyVector>(1);
        EXPECT_EQ(ml_nest2.size(), 3);
        EXPECT_EQ(ml_nest2.at<std::int64_t>(0), 5);
        EXPECT_EQ(ml_nest2.at<std::int64_t>(1), 6);
        EXPECT_EQ(ml_nest2.at<std::int64_t>(2), 7);
    }

    TEST(Parser, InlineTables) {
        auto source = R"(
inline_table = { a = "hello", b.x = "world", b.y = 10 }
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.value_entry_count(), 0);
        EXPECT_EQ(result.subtable_count(), 1);
        EXPECT_EQ(result.subtable_array_count(), 0);

        auto& inline_table = result.get<Table>("inline_table");
        EXPECT_EQ(inline_table.value_entry_count(), 1);
        EXPECT_EQ(inline_table.subtable_count(), 1);
        EXPECT_EQ(inline_table.subtable_array_count(), 0);

        EXPECT_EQ(inline_table.get<std::string>("a") , "hello");
        auto& inline_table_b = inline_table.get<Table>("b");
        EXPECT_EQ(inline_table_b.value_entry_count(), 2);
        EXPECT_EQ(inline_table_b.subtable_count(), 0);
        EXPECT_EQ(inline_table_b.subtable_array_count(), 0);

        EXPECT_EQ(inline_table_b.get<std::string>("x"), "world");
        EXPECT_EQ(inline_table_b.get<std::int64_t>("y"), 10);
    }

    TEST(Parser, InlineTablesMLStrings) {
        auto source = R"(
inline_table = { a = """
Here is a multiline
\"escaped\" string.""", b = "world", c = '''
And this is a literal one.''' }
again = { a = """
hello""" }
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.value_entry_count(), 0);
        EXPECT_EQ(result.subtable_count(), 2);
        EXPECT_EQ(result.subtable_array_count(), 0);

        auto& inline_table = result.get<Table>("inline_table");
        EXPECT_EQ(inline_table.get<std::string>("a"), "Here is a multiline\n\"escaped\" string.");
        EXPECT_EQ(inline_table.get<std::string>("b"), "world");
        EXPECT_EQ(inline_table.get<std::string>("c"), "And this is a literal one.");

        auto& again = result.get<Table>("again");
        EXPECT_EQ(again.get<std::string>("a"), "hello");
    }

    TEST(Parser, InlineTablesInSubtable) {
        auto source = R"(
[some_subtable]
inline_table = { a = "hello", b.x = "world", b.y = 10 }
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.value_entry_count(), 0);
        EXPECT_EQ(result.subtable_count(), 1);
        EXPECT_EQ(result.subtable_array_count(), 0);

        auto& some_subtable = result.get<Table>("some_subtable");
        EXPECT_EQ(some_subtable.value_entry_count(), 0);
        EXPECT_EQ(some_subtable.subtable_count(), 1);
        EXPECT_EQ(some_subtable.subtable_array_count(), 0);

        auto& inline_table = some_subtable.get<Table>("inline_table");
        EXPECT_EQ(inline_table.value_entry_count(), 1);
        EXPECT_EQ(inline_table.subtable_count(), 1);
        EXPECT_EQ(inline_table.subtable_array_count(), 0);

        EXPECT_EQ(inline_table.get<std::string>("a") , "hello");
        auto& inline_table_b = inline_table.get<Table>("b");
        EXPECT_EQ(inline_table_b.value_entry_count(), 2);
        EXPECT_EQ(inline_table_b.subtable_count(), 0);
        EXPECT_EQ(inline_table_b.subtable_array_count(), 0);

        EXPECT_EQ(inline_table_b.get<std::string>("x"), "world");
        EXPECT_EQ(inline_table_b.get<std::int64_t>("y"), 10);
    }


    TEST(Parser, InlineTablesMultilineNesting) {
        auto source = R"(
inline_table = {
    a = "hello", b = {
        x = "world", y = 10
    },
    c = "post"
}
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.value_entry_count(), 0);
        EXPECT_EQ(result.subtable_count(), 1);
        EXPECT_EQ(result.subtable_array_count(), 0);

        auto& inline_table = result.get<Table>("inline_table");
        EXPECT_EQ(inline_table.value_entry_count(), 2);
        EXPECT_EQ(inline_table.subtable_count(), 1);
        EXPECT_EQ(inline_table.subtable_array_count(), 0);

        EXPECT_EQ(inline_table.get<std::string>("a") , "hello");
        auto& inline_table_b = inline_table.get<Table>("b");
        EXPECT_EQ(inline_table_b.value_entry_count(), 2);
        EXPECT_EQ(inline_table_b.subtable_count(), 0);
        EXPECT_EQ(inline_table_b.subtable_array_count(), 0);

        EXPECT_EQ(inline_table_b.get<std::string>("x"), "world");
        EXPECT_EQ(inline_table_b.get<std::int64_t>("y"), 10);

        EXPECT_EQ(inline_table.get<std::string>("c"), "post");
    }

    TEST(Parser, InlineTablesContainingArrays) {
        auto source = R"(
inline_table = {
    a = "cheesecake",
    b = [1, 2, {x = "hello", y = "world"}, 4],
    c = "post"
}
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.value_entry_count(), 0);
        EXPECT_EQ(result.subtable_count(), 1);
        EXPECT_EQ(result.subtable_array_count(), 0);

        auto& inline_table = result.get<Table>("inline_table");
        EXPECT_EQ(inline_table.value_entry_count(), 3);
        EXPECT_EQ(inline_table.subtable_count(), 0);
        EXPECT_EQ(inline_table.subtable_array_count(), 0);

        EXPECT_EQ(inline_table.get<std::string>("a") , "cheesecake");
        EXPECT_EQ(inline_table.get<std::string>("c"), "post");

        auto& array_b = inline_table.get<AnyVector>("b");
        EXPECT_EQ(array_b.at<std::int64_t>(0), 1);
        EXPECT_EQ(array_b.at<std::int64_t>(1), 2);
        EXPECT_EQ(array_b.at<std::int64_t>(3), 4);

        auto& nested_subtable = array_b.at<Table>(2);
        EXPECT_EQ(nested_subtable.value_entry_count(), 2);
        EXPECT_EQ(nested_subtable.subtable_count(), 0);
        EXPECT_EQ(nested_subtable.subtable_array_count(), 0);

        EXPECT_EQ(nested_subtable.get<std::string>("x"), "hello");
        EXPECT_EQ(nested_subtable.get<std::string>("y"), "world");
    }

    TEST(Parser, InlineTablesContainedInArrays) {
        auto source = R"(
top_array = [
    { name = "Steven", age = 42 },
    { name = "Katie", age = 37 }
]
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.value_entry_count(), 1);
        EXPECT_EQ(result.subtable_count(), 0);
        EXPECT_EQ(result.subtable_array_count(), 0);

        auto& array = result.get<AnyVector>("top_array");
        ASSERT_EQ(array.size(), 2);
        auto& entry0 = array.at<Table>(0);
        EXPECT_EQ(entry0.get<std::string>("name"), "Steven");
        EXPECT_EQ(entry0.get<std::int64_t>("age"), 42);

        auto& entry1 = array.at<Table>(1);
        EXPECT_EQ(entry1.get<std::string>("name"), "Katie");
        EXPECT_EQ(entry1.get<std::int64_t>("age"), 37);
    }

      TEST(Parser, InlineTablesEmpty) {
        auto source = R"(
plain = {}
space = { }
newline = {
}
comment = { # comment
}
nested = { inner = {} }
in_array = [ {}, { x = 1 }, {} ]
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.value_entry_count(), 1); // in_array
        EXPECT_EQ(result.subtable_count(), 5);
        EXPECT_EQ(result.subtable_array_count(), 0);

        for (const std::string_view key : {"plain", "space", "newline", "comment"}) {
            auto& table = result.get<Table>(key);
            EXPECT_TRUE(table.empty());
        }

        auto& nested = result.get<Table>("nested");
        EXPECT_EQ(nested.value_entry_count(), 0);
        EXPECT_EQ(nested.subtable_count(), 1);
        EXPECT_TRUE(nested.get<Table>("inner").empty());

        auto& array = result.get<AnyVector>("in_array");
        ASSERT_EQ(array.size(), 3);
        EXPECT_TRUE(array.at<Table>(0).empty());
        EXPECT_EQ(array.at<Table>(1).get<std::int64_t>("x"), 1);
        EXPECT_TRUE(array.at<Table>(2).empty());
    }

    TEST(Parser, InlineTablesTrailingComma) {
        auto source = R"(
single = { b = 1, }
multi = {
    b = 1,
    c = 2,
}
comment = {
    b = 1, # comment
    # another comment
}
nested = { inner = { b = 1, }, }
)";
        Parser parser{std::string_view(source)};
        auto result_ptr = parser();
        auto& result = *result_ptr;

        EXPECT_EQ(result.value_entry_count(), 0);
        EXPECT_EQ(result.subtable_count(), 4);
        EXPECT_EQ(result.subtable_array_count(), 0);

        auto& single = result.get<Table>("single");
        EXPECT_EQ(single.value_entry_count(), 1);
        EXPECT_EQ(single.get<std::int64_t>("b"), 1);

        auto& multi = result.get<Table>("multi");
        EXPECT_EQ(multi.value_entry_count(), 2);
        EXPECT_EQ(multi.get<std::int64_t>("b"), 1);
        EXPECT_EQ(multi.get<std::int64_t>("c"), 2);

        auto& comment = result.get<Table>("comment");
        EXPECT_EQ(comment.value_entry_count(), 1);
        EXPECT_EQ(comment.get<std::int64_t>("b"), 1);

        auto& nested = result.get<Table>("nested");
        EXPECT_EQ(nested.value_entry_count(), 0);
        EXPECT_EQ(nested.subtable_count(), 1);
        EXPECT_EQ(nested.get<Table>("inner").get<std::int64_t>("b"), 1);
    }
}