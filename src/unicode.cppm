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
}
