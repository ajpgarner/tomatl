/**
 * @file test_unicode.cpp
 * @brief Unit tests for Unicode functions.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 28/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */


#include <gtest/gtest.h>

import std;
import tomatl;

namespace TOMatL::Tests {

    TEST(Unicode, UnicodePointToUTF8OneByte) {
        using namespace std::string_literals;
        EXPECT_EQ(unicode_point_to_utf8(0x0000).value(), "\x00"s);  // NUL (lower bound)
        EXPECT_EQ(unicode_point_to_utf8(0x0041).value(), "\x41"s);  // A
        EXPECT_EQ(unicode_point_to_utf8(0x007f).value(), "\x7f"s);  // DEL (upper bound)
    }

    TEST(Unicode, UnicodePointToUTF8TwoBytes) {
        using namespace std::string_literals;
        EXPECT_EQ(unicode_point_to_utf8(0x0080).value(), "\xc2\x80"s);  // C1 control (lower bound)
        EXPECT_EQ(unicode_point_to_utf8(0x00e9).value(), "\xc3\xa9"s);  // é
        EXPECT_EQ(unicode_point_to_utf8(0x07ff).value(), "\xdf\xbf"s);  // ߿ NKo taman sign (upper bound)
    }

    TEST(Unicode, UnicodePointToUTF8ThreeBytes) {
        using namespace std::string_literals;
        EXPECT_EQ(unicode_point_to_utf8(0x0800).value(), "\xe0\xa0\x80"s);  // ࠀ Samaritan alaf (lower bound)
        EXPECT_EQ(unicode_point_to_utf8(0x1000).value(), "\xe1\x80\x80"s);  // က Myanmar ka (bit 12 set)
        EXPECT_EQ(unicode_point_to_utf8(0x20ac).value(), "\xe2\x82\xac"s);  // €
        EXPECT_EQ(unicode_point_to_utf8(0xd7ff).value(), "\xed\x9f\xbf"s);  // last before surrogates
        EXPECT_EQ(unicode_point_to_utf8(0xe000).value(), "\xee\x80\x80"s);  // first after surrogates
        EXPECT_EQ(unicode_point_to_utf8(0xffff).value(), "\xef\xbf\xbf"s);  // noncharacter (upper bound)
    }

    TEST(Unicode, UnicodePointToUTF8FourBytes) {
        using namespace std::string_literals;
        EXPECT_EQ(unicode_point_to_utf8(0x10000).value(),  "\xf0\x90\x80\x80"s);  // 𐀀 Linear B A (lower bound)
        EXPECT_EQ(unicode_point_to_utf8(0x1f600).value(),  "\xf0\x9f\x98\x80"s);  // 😀
        EXPECT_EQ(unicode_point_to_utf8(0x40000).value(),  "\xf1\x80\x80\x80"s);  // unassigned (bit 18 set)
        EXPECT_EQ(unicode_point_to_utf8(0x10ffff).value(), "\xf4\x8f\xbf\xbf"s);  // noncharacter (upper bound)
    }

    TEST(Unicode, UnicodePointToUTF8BadInputs) {
        using namespace std::string_literals;
        const auto expected_error = std::unexpected(std::make_error_code(std::errc::argument_out_of_domain));
        EXPECT_EQ(unicode_point_to_utf8(0xd800), expected_error);      // first surrogate
        EXPECT_EQ(unicode_point_to_utf8(0xdfff), expected_error);      // last surrogate
        EXPECT_EQ(unicode_point_to_utf8(0x110000), expected_error);    // one past the maximum
        EXPECT_EQ(unicode_point_to_utf8(0xffffffff), expected_error);  // \UFFFFFFFF
    }

}
