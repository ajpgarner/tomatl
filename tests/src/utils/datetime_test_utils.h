/**
 * @file datetime_test_utils.h
 * @brief Datetime test functions
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 28/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

#pragma once

import std;
import tomatl;

namespace TOMatL::Tests {
    void validate_date(const Date& date,
        std::int32_t year, std::int32_t month, std::int32_t day);

    void validate_time(const Time& time,
        std::int32_t hour, std::int32_t min, std::int32_t sec, std::int32_t ms);

    void validate_offset(const std::chrono::minutes& offset, bool positive, std::int32_t hour, std::int32_t minute);

    void validate_datetime(const DateTime& datetime,
        std::int32_t year, std::int32_t month, std::int32_t day,
        std::int32_t hour, std::int32_t min, std::int32_t sec, std::int32_t ms);



}
