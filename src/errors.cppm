/**
 * @file errors.cppm
 * @brief Error types for failed parse and retrieval.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 29/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

export module tomatl:errors;
import std;

export namespace TOMatL {

    struct TOMatLError : public std::runtime_error {

        template<typename... Args>
        explicit TOMatLError(std::string_view str, Args...args)
            : std::runtime_error{std::format(str, std::forward<Args>(args)...)} {
        }
    };
    static_assert(std::is_nothrow_copy_constructible_v<TOMatLError>);

    struct ParseError : public TOMatLError {
        template<typename... Args>
        ParseError(const std::size_t line_number, std::string_view str, Args... args)
            : TOMatLError{"Parse error on line {}: {}", line_number, std::format(str, std::forward<Args>(args)...)
        }, line_number{line_number} { }

        std::size_t line_number;
    };
    static_assert(std::is_nothrow_copy_constructible_v<ParseError>);

}