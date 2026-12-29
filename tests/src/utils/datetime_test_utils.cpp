/**
 * @file datetime_test_utils.cpp
 * @brief Implementation of date-time test functions.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 28/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

#include <gtest/gtest.h>

#include "datetime_test_utils.h"

import std;
import tomatl;

namespace TOMatL::Tests {

    void validate_date(const Date& date,
            std::int32_t year, std::int32_t month, std::int32_t day) {
        EXPECT_EQ(date.year(), std::chrono::year(year));
        EXPECT_EQ(date.month(), std::chrono::month(month));
        EXPECT_EQ(date.day(), std::chrono::day(day));
    }

    void validate_time(const Time& time,
        std::int32_t hour, std::int32_t min, std::int32_t sec, std::int32_t ms) {
        EXPECT_EQ(time.hours(), std::chrono::hours(hour));
        EXPECT_EQ(time.minutes(), std::chrono::minutes(min));
        EXPECT_EQ(time.seconds(), std::chrono::seconds(sec));
        EXPECT_EQ(time.subseconds(), std::chrono::milliseconds(ms));
    }

    void validate_offset(const std::chrono::minutes& offset, const bool positive,
            const std::int32_t hour, const std::int32_t minute) {
        const std::int32_t sign = positive ? 1 : -1;
        const auto offset_hours = std::chrono::duration_cast<std::chrono::hours>(offset);
        EXPECT_EQ(offset_hours.count(), sign * hour);
        EXPECT_EQ((offset - offset_hours).count(), sign * minute);
    }

    void validate_datetime(const DateTime& datetime,
            std::int32_t year, std::int32_t month, std::int32_t day,
            std::int32_t hour, std::int32_t min, std::int32_t sec, std::int32_t ms) {

        // Split into date and time of day
        const auto midnight = std::chrono::floor<std::chrono::days>(datetime);
        const Date date{midnight};
        const Time time{datetime - midnight};

        // Check values
        EXPECT_EQ(static_cast<std::int32_t>(date.year()), year);
        EXPECT_EQ(static_cast<std::int32_t>(static_cast<unsigned>(date.month())), month);
        EXPECT_EQ(static_cast<std::int32_t>(static_cast<unsigned>(date.day())), day);
        EXPECT_EQ(time.hours().count(), hour);
        EXPECT_EQ(time.minutes().count(), min);
        EXPECT_EQ(time.seconds().count(), sec);
        EXPECT_EQ(time.subseconds().count(), ms);
    }
}