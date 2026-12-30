/**
 * @file date_parser.cpp
 * @brief Implementation for parsing dates.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 28/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

module tomatl;

import std;

namespace TOMatL {

    namespace {

        [[nodiscard]] std::optional<std::uint32_t> try_read(const std::string_view line, const std::size_t digits) {
            // Do not read if not long enough
            if (line.length() < digits) {
                return std::nullopt;
            }

            // Otherwise, try and parse characters:
            const char * str_begin = line.data();
            const char * str_end = str_begin + digits;
            std::uint32_t value;
            const auto [read_ptr, err_code] = std::from_chars(str_begin, str_end, value, 10);
            // If string not completely read (or another issue occured), do not return number.
            if (read_ptr != str_end) {
                return std::nullopt;
            }

            // Otherwise, return parsed number.
            return value;
        }

        [[nodiscard]] std::pair<std::optional<std::uint32_t>, std::size_t> try_read_millisecond(const std::string_view line) {
            const auto first_non_digit = std::min(line.find_first_not_of("0123456789"), line.length());
            if (first_non_digit == 0) {
                return {std::nullopt, 0};
            }
            const auto digits_to_read = std::min<std::size_t>(first_non_digit, 3);
            const char * str_begin = line.data();
            const char * str_end = str_begin + digits_to_read;
            std::uint32_t value;
            const auto [read_ptr, err_code] = std::from_chars(str_begin, str_end, value, 10);
            // @post read_ptr == str_end
            if (digits_to_read < 3) { // 2 or 1 digits read
                value *= 10;
                if (digits_to_read < 2) {
                    // 1 digit read
                    value *= 10;
                }
            }
            return {value, first_non_digit}; // Truncate beyond millisecond precision, but swallow characters
        }

        template <char what>
        [[nodiscard]] constexpr bool assert_char(const std::string_view line, const std::size_t where) {
            if (where >= line.length()) {
                return false;
            }
            return line.at(where) == what;
        }

        [[nodiscard]] constexpr bool assert_colon(const std::string_view line, const std::size_t where) {
            return assert_char<':'>(line, where);
        }
        [[nodiscard]] constexpr bool assert_dash(const std::string_view line, const std::size_t where) {
            return assert_char<'-'>(line, where);
        }
        [[nodiscard]] constexpr bool assert_dot(const std::string_view line, const std::size_t where) {
            return assert_char<'.'>(line, where);
        }

        [[nodiscard]] constexpr bool peek_offset(const std::string_view line) {
            if (line.empty()) {
                return false;
            }
            return line.starts_with('z') || line.starts_with('Z') || line.starts_with('+') || line.starts_with('-');
        }

    }

    std::optional<Date> DateParser::parse_date(const std::string_view line) noexcept {
        // YYYY
        const auto parsed_year = try_read(line.substr(0, 4), 4);
        if (!parsed_year.has_value()) {
            return std::nullopt;
        }

        // -
        if (!assert_dash(line, 4)) {
            return std::nullopt;
        }

        // MM
        const auto parsed_month = try_read(line.substr(5, 2), 2);
        if (!parsed_month.has_value() || (*parsed_month <= 0) || (*parsed_month > 12)) {
            return std::nullopt;
        }

        // -
        if (!assert_dash(line, 7)) {
            return std::nullopt;
        }

        // DD
        const auto parsed_day = try_read(line.substr(8, 2), 2);
        if (!parsed_day.has_value() || (*parsed_day <= 0) || (*parsed_day > 31)) {
            return std::nullopt;
        }

        // Assemble into date
        const auto constructed_date = std::make_optional<Date>(
            std::chrono::year{static_cast<int>(parsed_year.value())},
            std::chrono::month{parsed_month.value()},
            std::chrono::day{parsed_day.value()}
        );

        // Reject invalid dates
        if (!constructed_date->ok()) {
            return std::nullopt;
        }

        // Otherwise, produce date
        return constructed_date;
    }

    std::optional<Time> DateParser::parse_time(const std::string_view line, std::size_t * const consumed) noexcept {
        // By default, zero consumption...
        if (consumed) { *consumed = 0; }

        // hh (required)
        const auto parsed_hours = try_read(line.substr(0, 2), 2);
        if (!parsed_hours.has_value() || (*parsed_hours >= 24)) { // 24:00 not allowed
            return std::nullopt;
        }

        // :
        if (!assert_colon(line, 2)) {
            return std::nullopt;
        }

        // mm (required)
        const auto parsed_minutes = try_read(line.substr(3, 2), 2);
        if (!parsed_minutes.has_value() || (*parsed_minutes >= 60)) { // 10:60 not allowed
            return std::nullopt;
        }
        std::chrono::milliseconds resolved_time{std::chrono::hours{parsed_hours.value()} + std::chrono::minutes{parsed_minutes.value()}};

        // : (optional)
        if (!assert_colon(line, 5)) { // On failure, return as if hh:mm
            if (consumed) { *consumed = 5; }
            return std::make_optional<Time>(resolved_time);
        }

        // ss (optional)
        const auto parsed_seconds = try_read(line.substr(6, 2), 2);
        if (!parsed_seconds.has_value() || (*parsed_seconds >= 60)) {
            // We committed to seconds with `:`, so fail parse here...
            return std::nullopt;
        }
        resolved_time += std::chrono::seconds{parsed_seconds.value()};

        // Sub seconds (optional; must have decimal point)
        if (!assert_dot(line, 8)) {
            // On failure return as if hh:mm:ss
            if (consumed) { *consumed = 8; }
            return std::make_optional(Time{resolved_time});
        }

        // Consume as many DP as possible, but only read the first three
        auto [parsed_milliseconds, ms_chars_read] = try_read_millisecond(line.substr(9));
        if (!parsed_milliseconds.has_value()) {
            // We committed to subseconds with `.`, so fail parse here...
            return std::nullopt;
        }

        // Otherwise, report to millisecond accuracy, and truncate trailing digits
        resolved_time += std::chrono::milliseconds{parsed_milliseconds.value()};
        if (consumed) { *consumed = 9 + ms_chars_read; }

        return Time{resolved_time};
    }

    std::optional<std::chrono::minutes>
    DateParser::parse_offset(std::string_view line, std::size_t *consumed) noexcept {
        // By default, nothing read
        if (consumed) {*consumed = 0; }

        // Empty string is not an offset
        if (line.empty()) {
            return std::nullopt;
        }

        // Z or z -> no offset
        if (line.starts_with('z') || line.starts_with('Z')) {
            if  (consumed) { *consumed = 1; }
            return std::chrono::minutes{0};
        }

        // Read + or - sign
        bool positive;
        if (line.starts_with('+')) {
            positive = true;
        } else if (line.starts_with('-')) {
            positive = false;
        } else {
            // If not + or -, then do not parse or consume
            return std::nullopt;
        }
        line.remove_prefix(1);

        // hh
        auto parsed_hours = try_read(line.substr(0, 2), 2);
        if (!parsed_hours.has_value() || (*parsed_hours >= 24)) {
            return std::nullopt;
        }
        // :
        if (!assert_colon(line, 2)) {
            return std::nullopt;
        }
        // mm
        const auto parsed_minutes = try_read(line.substr(3, 2), 2);
        if (!parsed_minutes.has_value() || (*parsed_minutes >= 60)) {
            return std::nullopt;
        }

        // Parse time (and add direction)
        std::chrono::minutes resolved_time{std::chrono::hours{parsed_hours.value()} + std::chrono::minutes{parsed_minutes.value()}};
        if (!positive) {
            resolved_time *= -1;
        }
        if (consumed) { *consumed = 6; }
        return resolved_time;
    }

    DateParser::ParseResult DateParser::operator()(std::string_view line, std::size_t * consumed) noexcept {
        // Early exit on 'never-date'
        constexpr auto is_digit = [](const char c) { return c >= '0' && c <= '9'; };
        if (line.length() < 2 || !is_digit(line[0]) || !is_digit(line[1])) {
            if (consumed) { *consumed = 0; }
            return DidNotParse{};
        }

        // Otherwise, try to parse as date
        std::size_t cursor = 0;
        auto parsed_date = DateParser::parse_date(line);

        // No date...
        if (!parsed_date.has_value()) {
            // Might still have time?
            if (auto parsed_time = DateParser::parse_time(line, consumed); parsed_time.has_value()) {
                return parsed_time.value();
            }
            // Neither a date nor a time
            return DidNotParse{};
        }

        // Date acquired...
        cursor += 10; // Date string is 10 chars long.
        line.remove_prefix(cursor);

        // Do we have a ' ' or 'T'?
        if (line.empty() || !(line.starts_with(' ') || line.starts_with('T') || line.starts_with('t'))) {
            // No space or 'T', or nothing at all -> definitely a date.
            if (consumed) { *consumed = cursor; }
            return parsed_date.value();
        }

        const bool time_required = line.starts_with('T') || line.starts_with('t'); // If you write 'T' you must commit to a time.
        line.remove_prefix(1);

        std::size_t consumed_by_time_parse;
        const auto parsed_time = DateParser::parse_time(line, &consumed_by_time_parse);
        if (!parsed_time.has_value()) {
            if (time_required) {
                return DidNotParse{};
            } else {
                if (consumed) { *consumed = cursor; } // before the 'T' or ' '
                return parsed_date.value();
            }
        }
        cursor += 1 + consumed_by_time_parse;
        line.remove_prefix(consumed_by_time_parse);

        const DateTime date_time = std::chrono::local_days{parsed_date.value()} + parsed_time.value().to_duration();

        // If no offset, return raw date-time
        if (!peek_offset(line)) {
            // Record whole date-time length:
            if (consumed) { *consumed = cursor; }
            return date_time;
        }

        // Otherwise, try and read offset
        std::size_t consumed_by_offset;
        const auto parsed_offset = DateParser::parse_offset(line, &consumed_by_offset);
        if (!parsed_offset.has_value()) {
            // We committed to reading offset, but offset failed
            return DidNotParse{};
        }

        // Return date time with offset
        cursor += consumed_by_offset;
        if (consumed) { *consumed = cursor; }
        return OffsetDateTime{date_time, parsed_offset.value()};
    }
}
