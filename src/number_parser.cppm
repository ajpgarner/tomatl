/**
 * @file number_parser.cppm
 * @brief Tools for parsing strings into numbers (as per TOML specification).
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 30/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

export module tomatl:number_parser;
import std;

export namespace TOMatL {

    /// @brief Helper class, parses a std::int64_t, double or bool from a string.
    struct NumberParser {
        /// @brief Indicates that the DateParser could not parse from the supplied string
        struct DidNotParse {
            [[nodiscard]] bool operator==(const DidNotParse& rhs) const noexcept = default;
        };

        /// @brief Encodes the result of the numeric value parse.
        using ParseResult = std::variant<DidNotParse, std::int64_t, double, bool>;

        /// @brief Consumes the first integer encountered in `line` (in appropriate base).
        /// Returns a parsable integer string, and the number of characters from line consumed.
        /// If the string is going to be immediately parsed (i.e. via std::from_chars), then prefer using `parse_int`.
        static std::optional<std::string>
        extract_int_string(std::string_view line, int base, std::size_t * consumed = nullptr) noexcept;

        /// @brief Consumes the first double encountered in `line` (in appropriate base).
        /// Returns a parsable double string, and the number of characters from line consumed.
        /// If the string is going to be immediately parsed (i.e. via std::from_chars), then prefer using `parse_double`.
        static std::optional<std::string> extract_double_string(std::string_view line, std::size_t * consumed = nullptr) noexcept;

        /// @brief Reads the next integer from the start of `line` (if present) as a int64_t according to TOML rules:
        /// Strings leading with:
        ///     - 0x will be parsed as base 16 (hexadecimal).
        ///     - 0o will be parsed as base 8 (octal).
        ///     - 0b will be parsed as base 2 (binary).
        ///     - otherwise, non-prefix strings will be parsed as base 10 (decimal).
        /// Only decimal strings may have a leading + or -.
        /// Only decimal strings may be negative.
        /// Only non-decimal strings may have one or more leading zeros.
        /// @param line The string to parse.
        /// @param consumed The amount of characters parsed from the string.
        static std::optional<std::int64_t> parse_int(std::string_view line, std::size_t * consumed = nullptr) noexcept;

        /// @brief Reads the next double from the start of `line` (if present).
        /// @param line The string to parse.
        /// @param consumed The amount of characters parsed from the string.
        static std::optional<double> parse_double(std::string_view line, std::size_t * consumed = nullptr) noexcept;

        /// @brief Reads the next boolean from the start of `line` (if present).
        /// @param line The string to parse.
        /// @param consumed The amount of characters parsed from the string.
        static std::optional<bool> parse_bool(std::string_view line, std::size_t * consumed = nullptr) noexcept;

        /// Reads either an integer or a double from the start of `line`.
        /// @param line The string to parse.
        /// @param consumed The amount of characters parsed from the string.
        /// @return Either a double, a std::int64_t or a NumberParser::DidNotParse.
        static ParseResult operator()(std::string_view line, std::size_t * consumed = nullptr) noexcept;
    };

}
