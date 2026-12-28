/**
 * @file test_date_parser.cpp
 * @brief Unit tests for date parsing
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 28/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

#include <gtest/gtest.h>
#include "utils/datetime_test_utils.h"

import std;
import tomatl;

namespace TOMatL::Tests {

    namespace {
        void assert_parse_date(const std::string_view date_str,
                std::int32_t year, std::int32_t month, std::int32_t day) {
            SCOPED_TRACE(testing::Message() << "date_str = " << date_str);

            auto parsed_date = DateParser::parse_date(date_str);
            ASSERT_TRUE(parsed_date.has_value());
            validate_date(parsed_date.value(), year, month, day);
        }

        void assert_parse_time(const std::string_view time_str, const std::size_t consumed,
                std::int32_t hour, std::int32_t min, std::int32_t sec, std::int32_t ms) {
            SCOPED_TRACE(testing::Message() << "time_str = " << time_str);

            std::size_t actual_consumed;
            auto time = DateParser::parse_time(time_str, &actual_consumed);
            ASSERT_TRUE(time.has_value());
            EXPECT_EQ(actual_consumed, consumed);
            validate_time(time.value(), hour, min, sec, ms);
        }

        void assert_parse_offset(const std::string_view offset_str, const std::size_t consumed,
                                 bool sign, std::int32_t hour, std::int32_t minute) {
            SCOPED_TRACE(testing::Message() << "offset_str = " << offset_str);
            std::size_t actual_consumed;
            auto parsed_offset = DateParser::parse_offset(offset_str, &actual_consumed);
            ASSERT_TRUE(parsed_offset.has_value());
            EXPECT_EQ(actual_consumed, consumed);
            validate_offset(parsed_offset.value(), sign, hour, minute);
        }

        void assert_parse_datetime(const std::string_view datetime_str, const std::size_t consumed,
               std::int32_t year, std::int32_t month, std::int32_t day,
               std::int32_t hour, std::int32_t min, std::int32_t sec, std::int32_t ms) {
            SCOPED_TRACE(testing::Message() << "datetime_str = " << datetime_str);

            std::size_t actual_consumed;
            auto parsed_datetime = DateParser::operator()(datetime_str, &actual_consumed);
            ASSERT_TRUE(std::holds_alternative<DateTime>(parsed_datetime));
            EXPECT_EQ(actual_consumed, consumed);
            const auto& datetime = std::get<DateTime>(parsed_datetime);
            validate_datetime(datetime, year, month, day, hour, min, sec, ms);
        }

        void assert_parse_offset_datetime(const std::string_view datetime_str, std::size_t consumed,
            std::int32_t year, std::int32_t month, std::int32_t day,
            std::int32_t hour, std::int32_t min, std::int32_t sec, std::int32_t ms,
            bool offset_sign, std::int32_t offset_hours, std::int32_t offset_minutes
            ) {
            SCOPED_TRACE(testing::Message() << "datetime_str = " << datetime_str);

            std::size_t actual_consumed;
            auto parsed_datetime = DateParser::operator()(datetime_str, &actual_consumed);
            ASSERT_TRUE(std::holds_alternative<OffsetDateTime>(parsed_datetime));
            EXPECT_EQ(actual_consumed, consumed);
            const auto& offset_datetime = std::get<OffsetDateTime>(parsed_datetime);
            validate_datetime(offset_datetime.date_time, year, month, day, hour, min, sec, ms);
            validate_offset(offset_datetime.offset, offset_sign, offset_hours, offset_minutes);
        }
    }

    TEST(DateParser, Date) {
        // Good dates:
        assert_parse_date("1998-05-12", 1998, 5, 12);
        assert_parse_date("2024-02-29", 2024, 2, 29); // leap year
        assert_parse_date("2026-11-30T10:30:20", 2026, 11, 30); // ignore trailing time
        assert_parse_date("2028-01-01, \"trailing value\"", 2028, 1, 1); // ignore trailing values

        // Bad years
        EXPECT_FALSE(DateParser::parse_date("").has_value());
        EXPECT_FALSE(DateParser::parse_date("202").has_value());
        EXPECT_FALSE(DateParser::parse_date("-026-12-28").has_value());
        EXPECT_FALSE(DateParser::parse_date("abcd-12-28").has_value());
        EXPECT_FALSE(DateParser::parse_date("202x-12-28").has_value());

        // Wrong divider after year
        EXPECT_FALSE(DateParser::parse_date("2026").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026/12-28").has_value());

        // Bad months
        EXPECT_FALSE(DateParser::parse_date("2026-").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026-1").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026--1-28").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026-ab-28").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026-1-28").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026-00-28").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026-13-28").has_value());

        // Wrong/missing divider after month
        EXPECT_FALSE(DateParser::parse_date("2026-12").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026-12/28").has_value());

        // Bad days
        EXPECT_FALSE(DateParser::parse_date("2026-12-").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026-12-2").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026-12--1").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026-12-ab").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026-12-2x").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026-12-00").has_value());
        EXPECT_FALSE(DateParser::parse_date("2026-12-32").has_value());

        // Individual fields fine, but invalid dates for other reasons
        EXPECT_FALSE(DateParser::parse_date("2026-04-31").has_value()); // April has 30 days.
        EXPECT_FALSE(DateParser::parse_date("2026-02-29").has_value()); // Not a leap year.
        EXPECT_FALSE(DateParser::parse_date("1900-02-29").has_value()); // Also not a leap year.
    }


    TEST(DateParser, Time) {
        assert_parse_time("10:30", 5, 10, 30, 0, 0);
        assert_parse_time("23:17 ", 5, 23, 17, 0, 0);
        assert_parse_time("01:02:03", 8, 1, 2, 3, 0);
        assert_parse_time("11:22:33, trail", 8, 11, 22, 33, 0);
        assert_parse_time("11:22:33.1", 10, 11, 22, 33, 100);
        assert_parse_time("11:22:33.25", 11, 11, 22, 33, 250);
        assert_parse_time("10:20:30.25], \"next\"", 11, 10, 20, 30, 250);
        assert_parse_time("11:22:33.345", 12, 11, 22, 33, 345);
        assert_parse_time("11:22:33.12345", 14, 11, 22, 33, 123); // truncated .45
        assert_parse_time("11:22:33.05", 11, 11, 22, 33, 50);
        assert_parse_time("23:59:59.999", 12, 23, 59, 59, 999);

        // Bad hours
        EXPECT_FALSE(DateParser::parse_time("").has_value());
        EXPECT_FALSE(DateParser::parse_time("1").has_value());
        EXPECT_FALSE(DateParser::parse_time("ab:30").has_value());
        EXPECT_FALSE(DateParser::parse_time("1:30").has_value());
        EXPECT_FALSE(DateParser::parse_time("-1:30").has_value());
        EXPECT_FALSE(DateParser::parse_time("24:00").has_value());

        // Wrong divider after hours
        EXPECT_FALSE(DateParser::parse_time("10").has_value());
        EXPECT_FALSE(DateParser::parse_time("10-30").has_value());

        // Bad minutes
        EXPECT_FALSE(DateParser::parse_time("10:").has_value());
        EXPECT_FALSE(DateParser::parse_time("10:3").has_value());
        EXPECT_FALSE(DateParser::parse_time("10:ab").has_value());
        EXPECT_FALSE(DateParser::parse_time("10:3x").has_value());
        EXPECT_FALSE(DateParser::parse_time("10:-1").has_value());
        EXPECT_FALSE(DateParser::parse_time("10:60").has_value());

        // Bad seconds:
        EXPECT_FALSE(DateParser::parse_time("10:30:").has_value());
        EXPECT_FALSE(DateParser::parse_time("10:30:1").has_value());
        EXPECT_FALSE(DateParser::parse_time("10:30:ab").has_value());
        EXPECT_FALSE(DateParser::parse_time("10:30:1x").has_value());
        EXPECT_FALSE(DateParser::parse_time("10:30:-1").has_value());
        EXPECT_FALSE(DateParser::parse_time("10:30:61").has_value());
        EXPECT_FALSE(DateParser::parse_time("23:59:60").has_value());

        // Bad subseconds
        EXPECT_FALSE(DateParser::parse_time("10:30:15.").has_value());
        EXPECT_FALSE(DateParser::parse_time("10:30:15.x").has_value());
    }

    TEST(DateParser, Offset) {
        assert_parse_offset("Z", 1, true, 0, 0);
        assert_parse_offset("+00:00", 6, true, 0, 0);
        assert_parse_offset("-00:00", 6, false, 0, 0);
        assert_parse_offset("+10:30", 6, true, 10, 30);
        assert_parse_offset("-08:15", 6, false, 8, 15);
    }

    TEST(DateParser, Parse) {
        std::size_t consumed;
        auto expect_date = DateParser::operator()("2012-12-25", &consumed);
        ASSERT_TRUE(std::holds_alternative<Date>(expect_date));
        validate_date(std::get<Date>(expect_date), 2012, 12, 25);

        auto expect_time = DateParser::operator()("09:45:30", &consumed);
        ASSERT_TRUE(std::holds_alternative<Time>(expect_time));
        validate_time(std::get<Time>(expect_time), 9, 45, 30, 0);

        assert_parse_datetime("2010-10-15T09:30:25.325", 23,
            2010, 10, 15, 9, 30, 25, 325);
        assert_parse_datetime("2010-10-15T09:30:25.325 trailing", 23,
            2010, 10, 15, 9, 30, 25, 325);
        assert_parse_datetime("2010-10-15 09:30:25.325", 23,
            2010, 10, 15, 9, 30, 25, 325);
        assert_parse_datetime("2010-10-15 09:30:25.325  trailing", 23,
            2010, 10, 15, 9, 30, 25, 325);
        assert_parse_datetime("2010-10-15 09:30:26", 19,
            2010, 10, 15, 9, 30, 26, 0);
        assert_parse_datetime("2010-10-15 09:30:26  trailing", 19,
            2010, 10, 15, 9, 30, 26, 0);
        assert_parse_datetime("2010-10-15 09:45", 16,
          2010, 10, 15, 9, 45, 0, 0);
        assert_parse_datetime("2010-10-15 09:45 trailing", 16,
            2010, 10, 15, 9, 45, 0, 0);

        assert_parse_offset_datetime("2023-07-12T15:25:15Z", 20,
            2023, 7, 12, 15, 25, 15, 0,
            true, 0,0 );
        assert_parse_offset_datetime("2023-07-12T15:25:15+02:00", 25,
            2023, 7, 12, 15, 25, 15, 0,
            true, 2, 0);
        assert_parse_offset_datetime("1979-05-27T00:32:00-07:00", 25,
            1979, 5, 27, 0, 32, 0, 0,
            false, 7, 0);
        assert_parse_offset_datetime("2023-07-12T15:25:15.5Z", 22,
            2023, 7, 12, 15, 25, 15, 500,
            true, 0, 0);
        assert_parse_offset_datetime("2023-07-12T15:25:15.1239+05:30", 30,
            2023, 7, 12, 15, 25, 15, 123,
            true, 5, 30);
        assert_parse_offset_datetime("2023-07-12T15:25Z", 17,
            2023, 7, 12, 15, 25, 0, 0,
            true, 0, 0);
        assert_parse_offset_datetime("2023-07-12T15:25-03:30", 22,
            2023, 7, 12, 15, 25, 0, 0,
            false, 3, 30);
        assert_parse_offset_datetime("2023-07-12 15:25:15Z", 20,
            2023, 7, 12, 15, 25, 15, 0,
            true, 0, 0);
        assert_parse_offset_datetime("2023-07-12t15:25:15z", 20,
            2023, 7, 12, 15, 25, 15, 0,
            true, 0, 0);
        assert_parse_offset_datetime("2023-07-12T15:25:15Z # comment", 20,
            2023, 7, 12, 15, 25, 15, 0,
            true, 0, 0);
        assert_parse_offset_datetime("2023-07-12T15:25:15+02:00, \"next\"", 25,
            2023, 7, 12, 15, 25, 15, 0,
            true, 2, 0);
        assert_parse_offset_datetime("2024-01-01T00:30:00+01:00", 25,
            2024, 1, 1, 0, 30, 0, 0,
            true, 1, 0);
        assert_parse_offset_datetime("2024-02-29T23:59:59.999-12:00", 29,
            2024, 2, 29, 23, 59, 59, 999,
            false, 12, 0);
        assert_parse_offset_datetime("1969-12-31T23:59:59.999Z", 24,
            1969, 12, 31, 23, 59, 59, 999,
            true, 0, 0);
    }
}