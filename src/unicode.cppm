/**
 * @file unicode.cppm
 * @brief Unicode processing utilities.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 28/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

export module tomatl:unicode;
import std;

export namespace TOMatL {
/// @brief Encodes a Unicode point to a UTF-8 std::string
    constexpr std::expected<std::string, std::error_code> unicode_point_to_utf8(const std::uint32_t point) noexcept {
        std::expected<std::string, std::error_code> output;
        if (point > 0x10ffff || (point >= 0xd800 && point <= 0xdfff)) {
            output = std::unexpected(std::make_error_code(std::errc::argument_out_of_domain));
        } else if (point < 0x80) {
            *output += static_cast<char>(point);
        } else if (point < 0x800) {
            *output += static_cast<char>(0xc0 | (point >> 6));
            *output += static_cast<char>(0x80 | (point & 0x3f));
        } else if (point < 0x10000) {
            *output += static_cast<char>(0xe0 | (point >> 12));
            *output += static_cast<char>(0x80 | ((point >> 6) & 0x3f));
            *output += static_cast<char>(0x80 | (point & 0x3f));
        } else {
            *output += static_cast<char>(0xf0 | (point >> 18));
            *output += static_cast<char>(0x80 | ((point >> 12) & 0x3f));
            *output += static_cast<char>(0x80 | ((point >> 6) & 0x3f));
            *output += static_cast<char>(0x80 | (point & 0x3f));
        }
        return output;
    }

    /// @brief Gets the allowed character set for various bases.
    constexpr std::string_view numerals(const std::size_t base) {
        switch (base) {
            case 2:
                return "01";
            case 8:
                return "01234567";
            case 10:
                return "0123456789";
            case 16:
                return "0123456789abcdefABCDEF";
            default:
                throw std::domain_error{"Unsupported base."};
        }
    }

    /// @brief Gets the leading integer (as a string) from `line`.
    constexpr std::pair<std::string, std::size_t> extract_integer_string(std::string_view line, std::size_t base) {
        std::size_t cursor = 0;
        std::string_view numeral_sv = numerals(base);

        // Ignore leading '+' in base 10;
        if (base == 10) {
            if (line.starts_with('+')) {
                line.remove_prefix(1);
                cursor += 1;
            }
        }

        // Read numbers, removing `_`'s
        std::string read_number;
        bool underscored_allowed = false;

        // In base 10 only, number may start with negative sign.
        if (base == 10) {
            if (line.starts_with('-')) {
                read_number = "-";
                cursor += 1;
                line.remove_prefix(1);
            }

            // TOML disallows leading zeros
            if (line.starts_with("0")) {
                if (const auto next_chunk = std::min<std::size_t>(line.find_first_not_of(numeral_sv), line.size());
                    next_chunk == 1) { // "0", "+0" and "-0" are identical and allowed
                    return {"0", cursor+1};
                } else {
                    throw std::runtime_error{"Base 10 integer began with disallowed leading zero."};
                }
            }
        }

        // Consume until we reach something that isn't a number
        while (!line.empty()) {
            if (const auto next_chunk = std::min<std::size_t>(line.find_first_not_of(numeral_sv), line.size());
                    next_chunk >= 1) {
                underscored_allowed = true;
                read_number += line.substr(0, next_chunk);
                line.remove_prefix(next_chunk);
                cursor += next_chunk;
            } else if (line.starts_with("_")) {
                if (underscored_allowed) {
                    underscored_allowed = false;
                    line.remove_prefix(1);
                    cursor += 1;
                } else {
                    throw std::runtime_error{"Unexpected underscore while reading number."};
                }
            } else { // Number finished!
                break;
            }
        }

        // Detect issue with read:
        if (read_number.empty()) {
            throw std::runtime_error{"A number was expected, but was not provided."};
        } else if (!underscored_allowed) {
            throw std::runtime_error{"A number ended with an underscore (not allowed!)."};
        }

        // Return string, and amount read
        return {std::move(read_number), cursor};
    }

    constexpr std::pair<std::string, std::size_t> extract_double_string(std::string_view line) {
        // Read numbers, removing `_`'s
        std::string read_number;
        std::size_t cursor = 0;

        bool number_required = true;
        bool dp_allowed = true; // Only one allowed, and it must be before the exponent
        bool E_allowed = true; // Only one allowed, and it must have numbers to the left, and +/- or numbers to right
        bool pm_allowed = true; // Up to two allowed, one at start; one immediately following e/E; all with numbers to right.

        constexpr auto allowed_numerals = numerals(10);

        // Consume until we reach something that isn't a number
        while (!line.empty()) {
            if (const auto next_chunk = std::min<std::size_t>(line.find_first_not_of(allowed_numerals), line.size());
                    next_chunk >= 1) {
                read_number += line.substr(0, next_chunk);
                line.remove_prefix(next_chunk);
                cursor += next_chunk;
                pm_allowed = false;
                number_required = false;

            } else if (line.starts_with('+') || line.starts_with('-')) {
                if (!pm_allowed) { // Allowed even if number_required
                    throw std::runtime_error{"Unexpected +/- while reading number."};
                }
                if (!read_number.empty() || line.starts_with('-')) {
                    // Ignore leading +, but keep if after exponent
                    read_number += line.at(0);
                }
                line.remove_prefix(1);
                cursor += 1;

                pm_allowed = false;
                number_required = true;
            } else if (line.starts_with('.')) {
                if (!dp_allowed || number_required) {
                    throw std::runtime_error{"Unexpected decimal point while reading number."};
                }

                // Copy
                read_number += line.at(0);
                line.remove_prefix(1);
                cursor += 1;

                // Set expectations
                number_required = true; // Next character *MUST* be a number regardless.
                dp_allowed = false; // You get one!

            } else if (line.starts_with('e') || line.starts_with('E')) {
                if (!E_allowed || number_required) {
                    throw std::runtime_error{"Unexpected exponent marker while reading number."};
                }

                // Copy
                read_number += line.at(0);
                line.remove_prefix(1);
                cursor += 1;

                // Set expectations
                pm_allowed = true;
                dp_allowed = false;
                number_required = true; // Includes +/-
            } else if (line.starts_with("_")) {
                if (number_required) {
                    throw std::runtime_error{"Unexpected underscore while reading number."};
                }
                // No copy
                line.remove_prefix(1);
                cursor += 1;

                // Set expectations
                number_required = true;
            }  else {
                break;
            }
        }

        // Finished loop, while still expecting a number!
        if (number_required) {
            throw std::runtime_error{"Expected a digit while reading number."};
        }

        // Finally, check that we don't have any leading zeros...
        const auto digits = std::string_view{read_number}.substr(read_number.starts_with('-') ? 1 : 0);
        if (digits.size() > 1 && digits[0] == '0' && allowed_numerals.contains(digits[1])) {
            throw std::runtime_error{"Leading zeros are not allowed."};
        }

        return {std::move(read_number), cursor};
    }
}