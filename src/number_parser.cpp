/**
 * @file number_parser.cpp
 * @brief Implementation of tools for parsing strings into numbers (as per TOML specification).
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 30/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

module tomatl;
import std;

namespace TOMatL {

    namespace {


        /// @brief The value of each character as a (hexadecimal) digit, or 255 if it is not a digit.
        constexpr std::uint8_t DIGIT_VALUES[256] = {
            255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0x00 - 0x0F
            255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0x10 - 0x1F
            255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0x20 - 0x2F
              0,   1,   2,   3,   4,   5,   6,   7,   8,   9, 255, 255, 255, 255, 255, 255, // 0x30 - 0x3F ('0' to '9')
            255,  10,  11,  12,  13,  14,  15, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0x40 - 0x4F ('A' to 'F')
            255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0x50 - 0x5F
            255,  10,  11,  12,  13,  14,  15, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0x60 - 0x6F ('a' to 'f')
            255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0x70 - 0x7F
            255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0x80 - 0x8F
            255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0x90 - 0x9F
            255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0xA0 - 0xAF
            255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0xB0 - 0xBF
            255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0xC0 - 0xCF
            255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0xD0 - 0xDF
            255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0xE0 - 0xEF
            255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, // 0xF0 - 0xFF
        };

        template<int base> consteval std::int64_t bits_per_digit() noexcept { return 0; }
        template<> consteval std::int64_t bits_per_digit<2>() noexcept { return 1; }
        template<> consteval std::int64_t bits_per_digit<8>() noexcept { return 3; }
        template<> consteval std::int64_t bits_per_digit<16>() noexcept { return 4; }

        template<int base>
        struct NumberCaps {
            /// Number of bits per digit
            constexpr static std::size_t BITS_PER_DIGIT = bits_per_digit<base>();

            /// Maximum value that could admit one more digit...
            constexpr static std::int64_t LARGEST_SHIFTABLE = std::numeric_limits<std::int64_t>::max() / base;

            /// @brief True, if c is a digit.
            [[nodiscard]] constexpr static bool is_digit(const char c) noexcept {
                if constexpr (base <= 10) {
                    static_assert(base >= 1);
                    return c >= '0' && c <= '0' + base - 1;
                } else {
                    static_assert(base <= 16);
                    // Profiling indicated that branch misprediction of
                    //  (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')
                    // performed worse than the extra indirection.
                    return DIGIT_VALUES[static_cast<unsigned char>(c)] < base;
                }
            }
        };


        /// @brief Gets the first character that is not a digit in base, or npos if there is no such character.
        template<int base>
        constexpr std::string_view::size_type count_leading_digits(const std::string_view str) noexcept {
            for (std::string_view::size_type i = 0, iMax = str.length(); i < iMax; ++i) {
                if (!NumberCaps<base>::is_digit(*(str.data() + i))) {
                    return i;
                }
            }
            return str.length();
        }

        template<int base>
        constexpr std::pair<std::string_view::size_type, bool>
        count_numerical_chars(const std::string_view str, const std::string_view::size_type pos = 0) {
            for (std::string_view::size_type i = pos, iMax = str.length(); i < iMax; ++i) {
                if (const char c = *(str.data() + i); !NumberCaps<base>::is_digit(c) && (c != '_')) {
                    return {i, false};
                }
            }
            return {str.length(), false};
        }

        template<>
        constexpr std::pair<std::string_view::size_type, bool>
        count_numerical_chars<10>(const std::string_view str, const std::string_view::size_type pos) {
            bool is_float = false;
            for (std::string_view::size_type i = pos, iMax = str.length(); i < iMax; ++i) {
                const char c = *(str.data() + i);
                const bool char_indicates_float = (c == '.') || (c == 'e') || (c == 'E');
                is_float |= char_indicates_float;
                if (!char_indicates_float && !NumberCaps<10>::is_digit(c) && (c != '_') && (c != '+') && (c != '-')) {
                    return {i, is_float};
                }
            }
            return {str.length(), is_float};
        }

        std::array<char, 20> do_extract_int_char_buff(std::string_view line, std::size_t& write_cursor, std::size_t& read_cursor) {
            std::array<char, 20> output; // NOLINT(*-pro-type-member-init)
            write_cursor = 0;
            const std::size_t initial_read_cursor = read_cursor;

            if (line.starts_with('+')) {
                // Leading + forbidden outside of base 10
                            // But we do not copy into our buffer, as from_chars doesn't admit it.
                read_cursor += 1;
                line.remove_prefix(1);
            } else if (line.starts_with('-')) {
                // Leading - forbidden outside of base 10

                read_cursor += 1;
                line.remove_prefix(1);
                output[write_cursor++] = '-';
            }

            // TOML generally disallows leading zeros in base 10.
            if (line.starts_with('0')) { // Thus, any 0 must be singleton 0, +0 or -0 (all "0")
                output[0] = '0';
                write_cursor = 1;
                read_cursor += 1;
                return output;
            }

            bool underscored_allowed = false;
            // Consume until we reach something that isn't a number or an underscore
            while (!line.empty()) {
                if (const auto next_chunk = count_leading_digits<10>(line); next_chunk >= 1) {

                    if (write_cursor + next_chunk > 20) {
                        read_cursor = initial_read_cursor;
                        write_cursor = 0;
                        return output;
                        // throw std::runtime_error{"Number too long to parse."};
                    }

                    underscored_allowed = true;
                        // TODO: Or some memcpy-like alternative? Which would be quicker?
                        std::copy(line.begin(), line.begin() + next_chunk, output.begin() + write_cursor);
                        read_cursor += next_chunk;
                        write_cursor += next_chunk;
                        line.remove_prefix(next_chunk);
                } else if (line.starts_with('_')) {
                        if (underscored_allowed) {
                            underscored_allowed = false;
                            line.remove_prefix(1);
                            read_cursor += 1;
                        } else {
                            read_cursor = initial_read_cursor;
                            write_cursor = 0;
                            return output;
                            // throw std::runtime_error{"Unexpected underscore while reading number."};
                        }
                } else { // Number finished!
                        break;
                }
            }
            return output;
        }

        template<int base>
        std::optional<std::int64_t> do_parse_int(const std::string_view line, std::size_t * consumed = nullptr) {
            std::int64_t output = 0;
            std::size_t read_cursor = 0;
            bool read_digit_last = false;

            for (const std::size_t length = line.length(); read_cursor < length; ++read_cursor) {
                // Read character:
                const auto next_char = static_cast<unsigned char>(line.at(read_cursor));
                if (const auto val = static_cast<std::int64_t>(DIGIT_VALUES[next_char]); val < base) {
                    // Cannot fit any more digits into int64_t
                    if (output > NumberCaps<base>::LARGEST_SHIFTABLE) {
                        if (consumed) { *consumed = 0; }
                        return std::nullopt;
                    }
                    output = (output << NumberCaps<base>::BITS_PER_DIGIT) | val;
                    read_digit_last = true;
                } else if ((next_char == '_') && read_digit_last) {
                    read_digit_last = false;
                } else {
                     break;
                }
            }

            // Started/ended with _, or contained double __:
            if (!read_digit_last) {
                if (consumed) { *consumed = 0; }
                return std::nullopt;
            }

            if (consumed) { *consumed = read_cursor; }
            return output;
        }

        template<>
        std::optional<std::int64_t> do_parse_int<10>(const std::string_view line, std::size_t * consumed) {
            std::size_t read_cursor = 0;
            std::size_t write_cursor = 0;
            const auto extracted_buf = do_extract_int_char_buff(line, write_cursor, read_cursor);

            // If string extraction failed:
            if (write_cursor <= 0) {
                if (consumed) { * consumed = 0; }
                return std::nullopt;
            }

            // Try and parse...
            std::int64_t value;
            const char * str_begin = extracted_buf.begin();
            const char * str_end = str_begin + write_cursor;
            const auto result = std::from_chars(str_begin, str_end, value, 10);

            // If parse failed:
            if (result.ec != std::errc() || result.ptr != str_end) {
                if (consumed) { * consumed = 0; }
                return std::nullopt;
            }

            // Otherwise, success
            if (consumed) { * consumed = read_cursor; }
            return value;
        }

        std::optional<double> parse_special_double(std::string_view line, std::size_t * consumed) {
            if (line.starts_with("inf")) {
                if (consumed) { *consumed = 3; }
                return std::numeric_limits<double>::infinity();
            } else if (line.starts_with("+inf")) {
                if (consumed) { *consumed = 4; }
                return std::numeric_limits<double>::infinity();
            } else if (line.starts_with("-inf")) {
                if (consumed) { *consumed = 4; }
                return -std::numeric_limits<double>::infinity();
            } else if (line.starts_with("nan")) {
                if (consumed) { *consumed = 3; }
                return std::numeric_limits<double>::quiet_NaN();
            } else if (line.starts_with("+nan")) {
                if (consumed) { *consumed = 4; }
                return std::numeric_limits<double>::quiet_NaN();
            } else if (line.starts_with("-nan")) {
                if (consumed) { *consumed = 4; }
                return -std::numeric_limits<double>::quiet_NaN();
            } else {
                if (consumed) { *consumed = 0; }
                return std::nullopt;
            }
        }

        constexpr std::size_t SHORT_FORM_CUTOFF = 32; //!< String length, over which std::string is provided for buffer

        template<bool long_form>
        struct DoubleCharBuffer{ };

        template<> struct DoubleCharBuffer<false> {
            constexpr static bool LONG_FORM = false; //!< i.e. uses char array.
            using BufferType = std::array<char, SHORT_FORM_CUTOFF>;

            constexpr static bool append(BufferType& to, std::size_t& write_cursor, const std::string_view what) {
                if (write_cursor + what.length() <= SHORT_FORM_CUTOFF) {
                    // TODO: Or memcopy like function if faster? Or std::ranges::copy ??
                    std::copy(what.begin(), what.end(), to.data() + write_cursor);
                    write_cursor += what.length();
                    return true;
                }
                return false;
            }
            constexpr static bool append(BufferType& to, std::size_t& write_cursor, const char what_char) {
                if (write_cursor + 1 <= SHORT_FORM_CUTOFF) {
                    to[write_cursor] = what_char;
                    ++write_cursor;
                    return true;
                } else {
                    return false;
                }
            }

            constexpr static std::string_view view(const BufferType& buff, const std::size_t write_cursor) {
                return std::string_view(buff.data(), write_cursor);
            }
        };

        template<> struct DoubleCharBuffer<true> {
            constexpr static bool LONG_FORM = true; //!< i.e. uses string
            using BufferType = std::string;

            constexpr static bool append(BufferType& to, std::size_t& write_cursor, const std::string_view what) {
                to.append(what);
                write_cursor += what.length();
                return true;
            }
            constexpr static bool append(BufferType& to, std::size_t& write_cursor, const char what_char) {
                to.push_back(what_char);
                write_cursor += 1;
                return true;
            }

            constexpr static std::string_view view(const BufferType& buff, const std::size_t write_cursor) {
                return std::string_view(buff.data(), write_cursor);
            }
        };

        template<bool long_form>
        DoubleCharBuffer<long_form>::BufferType do_extract_double_char_buff(std::string_view line, std::size_t& write_cursor, std::size_t& read_cursor) noexcept {
            using OutputType = DoubleCharBuffer<long_form>;

            // Prepare outputs
            typename OutputType::BufferType output;
            write_cursor = 0;
            const std::size_t initial_read_cursor = read_cursor;

            // Read numbers, removing `_`'s
            bool number_required = true;
            bool dp_allowed = true; // Only one allowed, and it must be before the exponent
            bool E_allowed = true; // Only one allowed, and it must have numbers to the left, and +/- or numbers to right
            bool pm_allowed = true; // Up to two allowed, one at start; one immediately following e/E; all with numbers to right.

            // Consume until we reach something that isn't a number
            while (!line.empty()) {
                if (const auto next_chunk = count_leading_digits<10>(line); next_chunk >= 1) {
                    // If we read some numerals...?

                    if (!OutputType::append(output, write_cursor, line.substr(0, next_chunk))) {
                        // Early exit: unexpected OOM (would be an error!)
                        read_cursor = initial_read_cursor;
                        write_cursor = 0;
                        return output;
                    }

                    line.remove_prefix(next_chunk);
                    read_cursor += next_chunk;
                    pm_allowed = false;
                    number_required = false;

                } else if (line.starts_with('+') || line.starts_with('-')) {
                    if (!pm_allowed) { // Allowed even if number_required
                        read_cursor = initial_read_cursor;
                        write_cursor = 0;
                        return output;
                        // throw std::runtime_error{"Unexpected +/- while reading number."};
                    }


                    // Ignore leading +, but keep if after exponent
                    if ((write_cursor > 0) || line.starts_with('-')) {
                        OutputType::append(output, write_cursor, line.at(0));
                    }
                    line.remove_prefix(1);
                    read_cursor += 1;

                    pm_allowed = false;
                    number_required = true;
                } else if (line.starts_with('.')) {
                    if (!dp_allowed || number_required) {
                        // Early exit: unexpected OOM (would be an error!)
                        read_cursor = initial_read_cursor;
                        write_cursor = 0;
                        return output;
                        // throw std::runtime_error{"Unexpected decimal point while reading number."};
                    }

                    // Copy one char
                    OutputType::append(output, write_cursor, line.at(0));
                    line.remove_prefix(1);
                    read_cursor += 1;

                    // Set expectations
                    number_required = true; // Next character *MUST* be a number regardless.
                    dp_allowed = false; // You get one!

                } else if (line.starts_with('e') || line.starts_with('E')) {
                    if (!E_allowed || number_required) {
                        // Early exit: unexpected OOM (would be an error!)
                        read_cursor = initial_read_cursor;
                        write_cursor = 0;
                        return output;
                        // throw std::runtime_error{"Unexpected exponent marker while reading number."};
                    }

                    // Copy one char
                    OutputType::append(output, write_cursor, line.at(0));
                    line.remove_prefix(1);
                    read_cursor += 1;

                    // Set expectations
                    pm_allowed = true;
                    dp_allowed = false;
                    number_required = true; // Includes +/-
                } else if (line.starts_with('_')) {
                    if (number_required) {
                        // Early exit: unexpected OOM (would be an error!)
                        read_cursor = initial_read_cursor;
                        write_cursor = 0;
                        return output;
                        // throw std::runtime_error{"Unexpected underscore while reading number."};
                    }
                    // No copy
                    line.remove_prefix(1);
                    read_cursor += 1;

                    // Set expectations
                    number_required = true;
                }  else {
                    break;
                }
            }

            // Finished loop, while still expecting a number!
            if (number_required) {
                // Early exit: unexpected OOM (would be an error!)
                read_cursor = initial_read_cursor;
                write_cursor = 0;
                return output;
                // throw std::runtime_error{"Expected a digit while reading number."};
            }

            // Finally, check that we don't have any leading zeros...
            auto output_view = OutputType::view(output, write_cursor);
            const auto digits = output_view.substr(output_view.starts_with('-') ? 1 : 0);
            if ((digits.size() >= 2) && digits[0] == '0' && NumberCaps<10>::is_digit(digits[1])) {
                // Early exit: unexpected OOM (would be an error!)
                read_cursor = initial_read_cursor;
                write_cursor = 0;
                return output;
                //throw std::runtime_error{"Leading zeros are not allowed."};
            }
            return output;
        }

        template <bool long_form>
        std::optional<double> do_parse_double(const std::string_view line, std::size_t * consumed) noexcept {
            std::size_t write_cursor = 0;
            std::size_t read_cursor = 0;
            auto str = do_extract_double_char_buff<long_form>(line, write_cursor, read_cursor);

            // Nothing wrote...
            if (write_cursor == 0) {
                if (consumed) { *consumed = 0; }
                return std::nullopt;
            }

            // Otherwise something wrote, try to parse it...
            double value;
            const char * str_begin = str.data();
            const char * str_end = str_begin + write_cursor;
            const auto [ptr, ec] = std::from_chars(str_begin, str_end, value);
            if (ec != std::errc() || ptr != str_end) {
                if (consumed) { *consumed = 0; }
                return std::nullopt; // bad parse ?
            }

            if (consumed) { *consumed = read_cursor; }
            return value;
        }

    }

    std::optional<std::int64_t> NumberParser::parse_int(const std::string_view line, std::size_t *consumed) noexcept {

        std::size_t read_as_int = 0;

        std::optional<std::int64_t> maybe_value;
        bool read_base = false;
        if (line.starts_with("0x")) { // Commit to hexadecimal integer
            read_base = true;
            maybe_value = do_parse_int<16>(line.substr(2), &read_as_int);
        } else if (line.starts_with("0o")) { // Commit to octal integer
            read_base = true;
            maybe_value = do_parse_int<8>(line.substr(2), &read_as_int);
        } else if (line.starts_with("0b")) { // Commit to binary integer
            read_base = true;
            maybe_value = do_parse_int<2>(line.substr(2), &read_as_int);
        } else {
            maybe_value = do_parse_int<10>(line, &read_as_int);
        }

        if (!maybe_value.has_value()) {
            if (consumed) { *consumed = 0; }
            return std::nullopt;
        }

        // Report consumption:
        if (consumed) {
            *consumed = read_as_int + (read_base ? 2 : 0);
        }
        return maybe_value.value();
    }

    std::optional<double> NumberParser::parse_double(const std::string_view line, std::size_t *consumed) noexcept {
        // If string matches a special double, return that:
        if (auto maybe_special_double = parse_special_double(line, consumed);
                maybe_special_double.has_value()) {
            return maybe_special_double.value();
        }

        // Otherwise...
        if (const auto [number_str_upper_bound, _] = count_numerical_chars<10>(line);
            number_str_upper_bound > SHORT_FORM_CUTOFF) {
            return do_parse_double<true>(line, consumed);
        } else {
            return do_parse_double<false>(line, consumed);
        }
    }

    std::optional<bool> NumberParser::parse_bool(std::string_view line, std::size_t *consumed) noexcept {
        if (line.starts_with("true")) {
            if (consumed) { *consumed = 4; }
            return true;
        } else if (line.starts_with("false")) {
            if (consumed) { *consumed = 5; }
            return false;
        }
        return std::nullopt;
    }

    NumberParser::ParseResult NumberParser::operator()(const std::string_view line, std::size_t *consumed) noexcept {
        // If string matches a special double, return that:
        if (auto maybe_special_double = parse_special_double(line, consumed);
                maybe_special_double.has_value()) {
            return maybe_special_double.value();
        }

        // If string matches a bool, return that
        if (auto maybe_bool = parse_bool(line, consumed); maybe_bool.has_value()) {
            return maybe_bool.value();
        }

        // Does string lead with a base indicator?
        if (line.starts_with("0x")) { // Commit to hexadecimal integer
            if (auto result = do_parse_int<16>(line.substr(2), consumed); result.has_value()) {
                if (consumed) { *consumed += 2; /* 0x */ }
                return result.value();
            }
        } else if (line.starts_with("0o")) { // Commit to octal integer
            if (auto result = do_parse_int<8>(line.substr(2), consumed); result.has_value()) {
                if (consumed) { *consumed += 2; /* 0o */ }
                return result.value();
            }
        } else if (line.starts_with("0b")) { // Commit to binary integer
            if (auto result = do_parse_int<2>(line.substr(2), consumed); result.has_value()) {
                if (consumed) { *consumed += 2; /* 0b */ }
                return result.value();
            }
        } else { // Decimal number: may be floating point or integer.
            auto [definitive_number_end, is_double] = count_numerical_chars<10>(line,0);
            const std::string_view number_str = line.substr(0, definitive_number_end);
            if (is_double) { // Base 10 floating point
                if (auto result = (definitive_number_end > SHORT_FORM_CUTOFF) ?
                        do_parse_double<true>(line, consumed) : do_parse_double<false>(line, consumed);
                        result.has_value()) {
                    return result.value();
                }
            } else { // Base 10 integer
                if (auto result = do_parse_int<10>(number_str, consumed); result.has_value()) {
                    return result.value();
                }
            }
        }

        // Otherwise, no parse:
        if (consumed) { *consumed = 0; }
        return DidNotParse{};
    }
}