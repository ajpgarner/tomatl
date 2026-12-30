/**
 * @file date_parser.cppm
 * @brief Tools for parsing strings into dates.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 28/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

export module tomatl:date_parser;
import std;

export namespace TOMatL {

    /// @brief Represents a date and time.
    using DateTime = std::chrono::local_time<std::chrono::milliseconds>;

    /// @brief Represents a date
    using Date = std::chrono::year_month_day;

    /// @brief Represents a time of day
    using Time = std::chrono::hh_mm_ss<std::chrono::milliseconds>;

    /// @brief Represents a date and time, with a timezone offset.
    struct OffsetDateTime {
        DateTime date_time{};
        std::chrono::minutes offset{};
    };

    /// @brief Helper class, parses a OffsetDateTime, DateTime, Date or Time from string.
    struct DateParser {
        /// @brief Indicates that the DateParser could not parse from the supplied string
        struct DidNotParse {
            [[nodiscard]] bool operator==(const DidNotParse& rhs) const noexcept = default;
        };
        using ParseResult = std::variant<DidNotParse, OffsetDateTime, DateTime, Date, Time>;

        static std::optional<Date> parse_date(std::string_view line) noexcept;
        static std::optional<Time> parse_time(std::string_view line, std::size_t * consumed = nullptr) noexcept;
        static std::optional<std::chrono::minutes> parse_offset(std::string_view line, std::size_t * consumed = nullptr) noexcept;

        static ParseResult operator()(std::string_view line, std::size_t * consumed = nullptr) noexcept;

    };

}
