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

        template <int base> consteval std::string_view numerals() noexcept { return ""; }
        template<> consteval std::string_view numerals<2>() noexcept { return "01"; }
        template<> consteval std::string_view numerals<8>() noexcept { return "01234567"; }
        template<> consteval std::string_view numerals<10>() noexcept { return "0123456789"; }
        template<> consteval std::string_view numerals<16>() noexcept { return "0123456789abcdefABCDEF"; }

        template <int base> consteval std::string_view number_char_set() noexcept { return ""; }
        template<> consteval std::string_view number_char_set<2>() noexcept { return "_01"; }
        template<> consteval std::string_view number_char_set<8>() noexcept { return "_01234567"; }
        template<> consteval std::string_view number_char_set<10>() noexcept { return "0123456789+-_.eE"; }
        template<> consteval std::string_view number_char_set<16>() noexcept { return "_0123456789abcdefABCDEF"; }

        template<int base> consteval std::size_t longest_producible_int() noexcept { return 64; }
        template<> consteval std::size_t longest_producible_int<2>() noexcept { return 64; } // e.g. 1 followed by 63 0s.
        template<> consteval std::size_t longest_producible_int<8>() noexcept { return 21; } // e.g. 777777777777777777777
        template<> consteval std::size_t longest_producible_int<10>() noexcept { return 20; } // e.g -9223372036854775808
        template<> consteval std::size_t longest_producible_int<16>() noexcept { return 16; } // e.g. 1234567812345678

        template<int base>
        struct NumberCaps {
            constexpr static std::string_view NUMERALS = numerals<base>();
            constexpr static std::string_view NUMBER_CHAR_SET = number_char_set<base>();
            constexpr static std::size_t LONGEST_OUTPUT_STRING = longest_producible_int<base>();

            using IntCharBuffer = std::array<char, LONGEST_OUTPUT_STRING>;
        };

        template<int base>
        NumberCaps<base>::IntCharBuffer do_extract_int_char_buff(std::string_view line, std::size_t& write_cursor, std::size_t& read_cursor) {
            typename NumberCaps<base>::IntCharBuffer output; // NOLINT(*-pro-type-member-init)
            write_cursor = 0;
            const std::size_t initial_read_cursor = read_cursor;

            if (line.starts_with('+')) {
                // Leading + forbidden outside of base 10
                if constexpr (base != 10) {
                    write_cursor = 0;
                    read_cursor = initial_read_cursor;
                    return output;
                }
                // But we do not copy into our buffer, as from_chars doesn't admit it.
                read_cursor += 1;
                line.remove_prefix(1);
            } else if (line.starts_with('-')) {
                // Leading - forbidden outside of base 10
                if constexpr (base != 10) {
                    write_cursor = 0;
                    read_cursor = initial_read_cursor;
                    return output;
                }
                read_cursor += 1;
                line.remove_prefix(1);
                output[write_cursor++] = '-';
            }

            // In base 10 only, number must be zero if it starts with zero.
            if constexpr (base == 10) {
                // TOML generally disallows leading zeros in base 10.
                if (line.starts_with('0')) { // Thus, any 0 must be singleton 0, +0 or -0 (all "0")
                    output[0] = '0';
                    write_cursor = 1;
                    return output;
                }
            } else {
                // Otherwise, skip leading zeros as irrelevant
                if (auto first_nonzero = std::min(line.find_first_not_of('0'), line.length());
                        first_nonzero > 0) { // Did skip...
                    read_cursor += first_nonzero;
                    line.remove_prefix(first_nonzero);

                    // But was number *only* zeros?
                    if (line.empty() || !numerals<base>().contains(line.at(0))) {
                        output[0] = '0';
                        write_cursor = 1;
                        return output;
                    }
                }
            }


            bool underscored_allowed = false;
            // Consume until we reach something that isn't a number or an underscore
            while (!line.empty()) {
                if (const auto next_chunk = std::min<std::size_t>(line.find_first_not_of(numerals<base>()), line.size());
                        next_chunk >= 1) {

                    if (write_cursor + next_chunk > NumberCaps<base>::LONGEST_OUTPUT_STRING) {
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
        std::optional<std::int64_t> do_parse_int(std::string_view line, std::size_t * consumed = nullptr) {
            std::size_t read_cursor = 0;
            std::size_t write_cursor = 0;
            auto extracted_buf = do_extract_int_char_buff<base>(line, write_cursor, read_cursor);

            // If string extraction failed:
            if (write_cursor <= 0) {
                if (consumed) { * consumed = 0; }
                return std::nullopt;
            }

            // Try and parse...
            std::int64_t value;
            const char * str_begin = extracted_buf.begin();
            const char * str_end = str_begin + write_cursor;
            const auto result = std::from_chars(str_begin, str_end, value, base);

            // If parse failed:
            if (result.ec != std::errc() || result.ptr != str_end) {
                if (consumed) { * consumed = 0; }
                return std::nullopt;
            }

            // Otherwise, success
            if (consumed) { * consumed = read_cursor; }
            return value;
        }


        template<int base>
        std::optional<std::string> do_extract_int_string(std::string_view line, std::size_t * consumed = nullptr) {
            std::size_t write_cursor = 0;
            std::size_t read_cursor = 0;
            auto buff = do_extract_int_char_buff<base>(line, write_cursor, read_cursor);

            // Report volume read
            if (consumed) {
                *consumed = read_cursor;
            }

            // Return string if there is one
            if (write_cursor > 0) {
                return std::string(buff.begin(), write_cursor);
            } else {
                return std::nullopt;
            }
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


        template<bool long_form>
        struct DoubleCharBuffer{ };

        constexpr std::size_t SHORT_FORM_CUTOFF = 32;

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


        //std::optional<std::string>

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
                if (const auto next_chunk = std::min<std::size_t>(
                    line.find_first_not_of(NumberCaps<10>::NUMERALS), line.size());
                        next_chunk >= 1) { // If we read some numerals...?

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
            if (digits.size() > 1 && digits[0] == '0' && NumberCaps<10>::NUMERALS.contains(digits[1])) {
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
            const auto result = std::from_chars(str_begin, str_end, value);
            if (result.ec != std::errc() || result.ptr != str_end) {
                if (consumed) { *consumed = 0; }
                return std::nullopt; // bad parse ?
            }

            if (consumed) { *consumed = read_cursor; }
            return value;
        }

    }

    std::optional<std::string>
    NumberParser::extract_int_string(const std::string_view line, const int base, std::size_t * consumed) noexcept {
        switch (base) {
            case 2:
                return do_extract_int_string<2>(line, consumed);
            case 8:
                return do_extract_int_string<8>(line, consumed);
            case 10:
                return do_extract_int_string<10>(line, consumed);
            case 16:
                return do_extract_int_string<16>(line, consumed);
            default:
                if (consumed) { *consumed = 0; }
                return std::nullopt; // Unknown base
        }
    }

    std::optional<std::string>
    NumberParser::extract_double_string(std::string_view line, std::size_t *consumed) noexcept {
        // First, check if we have a special double:
        std::size_t special_consumed = 0;
        auto maybe_special = parse_special_double(line, &special_consumed);
        if (maybe_special.has_value()) {
            if (consumed) { *consumed = special_consumed; }
            std::size_t sign_offset = line.starts_with('+') ? 1 : 0;
            return std::string{line.substr(sign_offset, special_consumed - sign_offset)};
        }

        // Truncate if we can?
        std::size_t read_cursor = 0;
        std::size_t write_cursor = 0;
        if (const auto number_str_upper_bound = std::min(
                line.find_first_not_of(NumberCaps<10>::NUMBER_CHAR_SET), line.length()
                ); number_str_upper_bound > SHORT_FORM_CUTOFF) {
            auto buff = do_extract_double_char_buff<true>(
                line.substr(0, number_str_upper_bound), write_cursor, read_cursor);

            if (write_cursor > 0) {
                if (consumed) { *consumed = read_cursor; }
                return buff;
            }
        } else {
            auto buff = do_extract_double_char_buff<false>(
                line.substr(0, number_str_upper_bound), write_cursor, read_cursor);
            if (write_cursor > 0) {
                if (consumed) { *consumed = read_cursor; }
                return std::string(buff.data(), write_cursor);
            }
        }

        // Did not read
        if (consumed) { *consumed = 0; }
        return std::nullopt;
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
        if (const auto number_str_upper_bound = std::min(
                line.find_first_not_of(NumberCaps<10>::NUMBER_CHAR_SET), line.length()
                ); number_str_upper_bound > SHORT_FORM_CUTOFF) {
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
        std::size_t cursor = 0;
        int base = 10;
        std::string_view number_set = NumberCaps<10>::NUMBER_CHAR_SET;
        if (line.starts_with("0x")) { // Commit to hexadecimal integer
            base = 16;
            cursor += 2;
            number_set = NumberCaps<16>::NUMBER_CHAR_SET;
        } else if (line.starts_with("0o")) { // Commit to octal integer
            base = 8;
            cursor += 2;
            number_set = NumberCaps<8>::NUMBER_CHAR_SET;
        } else if (line.starts_with("0b")) { // Commit to binary integer
            base = 2;
            cursor += 2;
            number_set = NumberCaps<2>::NUMBER_CHAR_SET;
        }

        const auto definitive_number_end = std::min(line.find_first_not_of(number_set, cursor),line.length());
        const std::string_view number_str = line.substr(cursor, definitive_number_end - cursor);

        if ((base == 10) && (number_str.find_first_of(".eE") < number_str.length())) { // Try parse as double?

            // Try to parse double:
            std::optional<double> maybe_double;
            if (definitive_number_end > SHORT_FORM_CUTOFF) {
                maybe_double = do_parse_double<true>(line, consumed);
            } else {
                maybe_double = do_parse_double<false>(line, consumed);
            }
            if (maybe_double.has_value()) {
                return maybe_double.value();
            } else {
                return DidNotParse{};
            }
        } else { // Otherwise, try parse as int...
            std::size_t consumed_as_int = 0;
            std::optional<std::int64_t> maybe_int;
            switch (base) {
                case 2:
                    maybe_int = do_parse_int<2>(number_str, &consumed_as_int);
                    break;
                case 8:
                    maybe_int = do_parse_int<8>(number_str, &consumed_as_int);
                    break;
                case 10:
                    maybe_int = do_parse_int<10>(number_str, &consumed_as_int);
                    break;
                case 16:
                    maybe_int = do_parse_int<16>(number_str, &consumed_as_int);
                    break;
                default:
                    maybe_int = std::nullopt;
                    break;
            }

            // Did parse succeed?
            if (maybe_int.has_value()) {
                if (consumed) { *consumed = cursor + consumed_as_int; }
                return maybe_int.value();
            }
        }

        // Otherwise, no parse:
        if (consumed) { *consumed = 0; }
        return DidNotParse{};
    }
}