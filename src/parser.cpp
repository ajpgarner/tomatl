/**
 * @file parser.cpp
 * @brief A simple TOML parser.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 22/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

module tomatl;

import std;
import :unicode;

namespace TOMatL {

    namespace {
        /// @brief Find single " that isn't preceded by '\'.
        [[nodiscard]] std::string_view::size_type find_first_unescaped_quote(const std::string_view block) {
            std::size_t pos = 0;
            while ((pos = block.find_first_of("\\\"", pos)) != std::string_view::npos) {
                if (block[pos] == '"') {
                    return pos; // Found unescaped "
                }
                pos += 2; // Otherwise, found \ so skip whatever was escaped...
            }
            return std::string_view::npos;
        }

        /// @brief  Find three double quotes in a row, ignoring those escaped by `\`.
        /// This seeks for the string end; it accepts up to two double quotes at the end of the delimited string.
        [[nodiscard]] std::string_view::size_type find_ending_unescaped_triple_quote(const std::string_view block) {
            std::size_t pos = 0;
            while ((pos = block.find_first_of("\\\"", pos)) != std::string_view::npos) {
                // Skip anything escaped
                if (block[pos] == '\\') {
                     pos += 2;
                     continue;
                }

                // Find a bunch of " in a row?
                const auto last_pos = std::min(block.find_first_not_of('"', pos), block.length());
                if (const auto run = last_pos - pos; run >= 3) {
                    // run = 3 is usual end; run = 4, run = 5 takes also one or two " inside the quoted string.
                    return pos + std::min<std::size_t>(run - 3, 2);
                }
                pos = last_pos; // Otherwise skip single " and double ""
            }
            return std::string_view::npos;
        }

        /// @brief  Find three triple quotes in a row.
        /// This seeks for the string end; it accepts up to two double quotes at the end of the delimited string.
        [[nodiscard]] std::string_view::size_type find_ending_triple_literal_quote(const std::string_view block) {
            std::size_t pos = 0;
            while ((pos = block.find_first_of('\'', pos)) != std::string_view::npos) {
                const auto last_pos = std::min(block.find_first_not_of('\'', pos), block.length());
                if (const auto run = last_pos - pos; run >= 3) {
                    // run = 3 is usual end; run = 4, run = 5 takes also one or two ' inside the quoted string.
                    return pos + std::min<std::size_t>(run - 3, 2);
                }
                pos = last_pos;
            }
            return std::string::npos;
        }

        /// @brief Removes leading whitespace from block.
        /// @return The number of characters skipped.
        std::string_view::size_type trim_leading_whitespace(std::string_view& block) {
            const auto line_start = block.find_first_not_of(" \t", 0);
            const auto consumed= std::min(block.size(), line_start);
            block.remove_prefix(consumed);
            return consumed;
        }

        /// @brief Gets the allowed character set for an unquoted key
        constexpr std::string_view s_plain_key_chars =
            "abcdefghijklmnopqrstuvwxyz"
            "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
            "0123456789_-";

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

        void assert_comma_not_expected(const bool comma_expected, const std::size_t line_number, const std::string_view err_context) {
            if (comma_expected) {
                // throw ParseError{line_number, ""

                throw std::runtime_error{
                    std::format("Unexpected {} on line {} (a comma was expected).", err_context, line_number)
                };
            }
        }
    }

    std::string Parser::unescape(std::string_view block, std::size_t line_number) {
        auto as_unicode_point = [line_number](std::string_view full_seq) -> std::string {
            // Sequence must include at least the first two bytes
            if (full_seq.length() <= 2) {
                throw std::invalid_argument{
                    std::format("Invalid escape sequence {} on line {}.", full_seq, line_number)
                };
            }

            // First, read hex value:
            std::uint32_t value;
            const char* first = full_seq.data() + 2;
            const char* last  = first + (full_seq.length() - 2);
            auto [end_ptr, err] = std::from_chars(first, last, value, 16);
            if (auto [end_ptr, err] = std::from_chars(first, last, value, 16);
                    err != std::errc{} || end_ptr != last) {
                throw std::invalid_argument{
                    std::format("Invalid escape sequence {} on line {} (expected hex-encoded unicode point).", full_seq, line_number)
                };
            }

            // Encode Unicode point into UTF-8
            auto encoded_string = unicode_point_to_utf8(value);
            if (!encoded_string.has_value()) {
                throw std::invalid_argument{
                    std::format("Invalid unicode sequence {} on line {}.", full_seq, line_number)
                };
            }
            return encoded_string.value();
        };

        std::string output;
        output.reserve(block.length()); // Could be less, as backslashes 'delete'
        do {
            const auto next_escape_idx = block.find('\\', 0);
            // No further escapes found, append to end:
            if (next_escape_idx == block.npos) {
                output += block;
                break;
            }

            // Otherwise, first copy up to the next escape:
            output += block.substr(0, next_escape_idx);

            // Get the escape sequence
            std::string_view full_seq = block.substr(next_escape_idx, 2);

            // Escape sequence was in fact a singular trailing '\':
            if (full_seq.length() != 2) {
                output += "\\"; // leave it in!
                break;
            }

            if (const char escape_type = full_seq.at(1); escape_type == 'b') {
                output += static_cast<char>(0x08); // backspace
            }  else if (escape_type == 't') {
                output += static_cast<char>(0x09); // tab
            } else if (escape_type == 'n') {
                output += static_cast<char>(0x0a); // new line
            } else if (escape_type == 'f') {
                output += static_cast<char>(0x0c); // form feed
            } else if (escape_type == 'r') {
                output += static_cast<char>(0x0d); // carriage return
            } else if (escape_type == 'e') {
                output += static_cast<char>(0x1b); // escape
            } else if (escape_type == '"') {
                output += static_cast<char>(0x22); // quote "
            } else if (escape_type == '\\') {
                output += static_cast<char>(0x5c); // backslash '\'
            } else if (escape_type == 'x' || escape_type == 'u' || escape_type == 'U') {
                // Unicode point
                const std::size_t n_digits = escape_type == 'x' ? 2 : escape_type == 'u' ? 4 : 8;
                full_seq = block.substr(next_escape_idx, 2 + n_digits);
                if (full_seq.length() != 2 + n_digits) {
                    throw std::invalid_argument{
                        std::format("Escape sequence \\{} was not followed by the expected {} hex characters on line {}",
                                    escape_type, n_digits, line_number)
                    };
                }
                output += as_unicode_point(full_seq);
            } else {
                // "All other escape sequences ... are reserved; if they are used, TOML should produce an error."
                throw std::invalid_argument{
                    std::format("Unallowed escape sequence {} was used on line {}", full_seq, line_number)
                };
            }

            // Skip to next block of text
            block.remove_prefix(next_escape_idx+full_seq.length());
        } while (!block.empty());

        return output;
    }

    std::pair<std::string, std::size_t> Parser::read_next_key(std::string_view block, std::size_t line_number) {
        // Quoted key: " ... "
        if (block.starts_with('"')) {
            const auto key_end = find_first_unescaped_quote(block.substr(1));
            if (key_end == block.npos) {
                throw std::invalid_argument{
                    std::format("End quote for quoted key not found on line {}", line_number)
                };
            }
            // De-escape string, and ensure it's not empty
            auto unesc_key = unescape(block.substr(1, key_end), line_number);
            if (unesc_key.empty()) {
                throw std::invalid_argument{
                    std::format("A quoted key was empty on line {}", line_number)
                };
            }
            return {unesc_key, key_end+2};
        }

        // Literal quoted key: ' ... '
        if (block.starts_with('\'')) {
            const auto key_end = block.find('\'', 1); // No \' permitted in single line literal key.
            if (key_end == block.npos) { // No end quote -> error
                throw std::invalid_argument{
                    std::format("End quote for literal quoted key not found on line {}", line_number)
                };
            }
            if (key_end == 1) { // Empty key -> error
                throw std::invalid_argument{
                    std::format("A literal quoted key was empty on line {}", line_number)
                };
            }
            // Otherwise, take key exactly as is it was provided:
            return {std::string(block.substr(1, key_end-1)), key_end+1};
        }

        // Unquoted key [A-Za-z0-9_-]
        const auto key_end = block.find_first_not_of(s_plain_key_chars);
        if (key_end == block.npos || key_end == 0) {
            throw std::invalid_argument{
                std::format("A key was expected but not found on line {}", line_number)
              };
        }
        // Can take key exactly as is it:
        return {std::string(block.substr(0, key_end)), key_end};
    }

    /// @brief Gets the leading integer (as a string) from `line`.
    std::pair<std::string, std::size_t> Parser::extract_integer_string(std::string_view line, std::size_t base) {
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

    std::pair<std::string, std::size_t> Parser::extract_double_string(std::string_view line) {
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

    Parser::Parser(std::string_view file_data) : m_input_file{file_data} {
        m_root_table = std::make_unique<Table>();
        m_current_global_table = m_root_table.get();
        parse();
    }

    void Parser::parse() {
        m_current_line = 0;
        std::size_t m_cursor = 0;
        // Skip byte-order-encoding (if present)
        if (m_input_file.starts_with("\xEF\xBB\xBF")) {
            m_cursor += 3;
        }
        while (m_cursor < m_input_file.length()) {
            // Get index of next EOL
            const auto index_eol = m_input_file.find('\n', m_cursor);

            // Get line:
            auto line = m_input_file.substr(m_cursor, index_eol - m_cursor);

            // `\n` and `\r\n` are treated equivalently, but for multiline string literals we must remember which
            if ((index_eol != m_input_file.npos) && line.ends_with('\r')) {
                line.remove_suffix(1);
                m_current_line_ending = "\r\n";
            } else {
                m_current_line_ending = "\n";
            }

            // Handle line
            parse_line(line);

            // Advance cursor (or break loop at end of file)
            if (index_eol == m_input_file.npos) {
                break;
            }
            m_cursor = index_eol+1;
            ++m_current_line;
        }

        switch (m_state) {
            case ParserState::MultilineString:
                throw std::runtime_error{"Unexpected end of file before multi-line string concludes."};
            case ParserState::MultilineLiteralString:
                throw std::runtime_error{"Unexpected end of file before multi-line string literal concludes."};
            case ParserState::InlineArray:
                throw std::runtime_error{"Unexpected end of file before inline array concludes."};
            case ParserState::InlineTable:
                throw std::runtime_error{"Unexpected end of file before inline table concludes."};
            case ParserState::Neutral:
                break;
        }

    }

    void Parser::parse_line(const std::string_view line) {
        switch (m_state) {
            case ParserState::Neutral:
                parse_line_neutral(line);
                break;
            case ParserState::InlineArray:
                parse_line_inline_array(line);
                break;
            case ParserState::InlineTable:
                parse_line_inline_table(line);
                break;
            case ParserState::MultilineString: {
                auto [continues_on_new_line, updated_line] = parse_line_ml_string(line);
                if (!continues_on_new_line) {
                    parse_ml_string_tail(updated_line, "multi-line string");
                }
            }   break;
            case ParserState::MultilineLiteralString: {
                auto [continues_on_new_line, updated_line] = parse_line_ml_literal_string(line);
                if (!continues_on_new_line) {
                    parse_ml_string_tail(updated_line, "multi-line literal string");
                }
            }   break;
        }
    }

    void Parser::parse_ml_string_tail(const std::string_view line, const std::string_view error_context) {
        switch (m_state) {
            case ParserState::InlineArray:
                parse_line_inline_array(line);
                break;
            case ParserState::InlineTable:
                parse_line_inline_table(line);
                break;
            case ParserState::Neutral:
                disallow_non_comment_tail(line, error_context);
                break;
            default:
            case ParserState::MultilineString:
            case ParserState::MultilineLiteralString:
                throw std::logic_error{"Multi-line string was not closed before its tail was parsed."};
        }
    }

    std::string_view::size_type Parser::parse_qualified_key(std::string_view line, const std::string_view terminator) {
        m_current_key_stack.clear();
        std::size_t total_consumed = 0;
        do {
            // Read key portion
            auto [key, consumed] = Parser::read_next_key(line, m_current_line);
            m_current_key_stack.emplace_back(std::move(key));
            total_consumed += consumed;
            line.remove_prefix(consumed);

            total_consumed += trim_leading_whitespace(line);

            // Nothing else, we only have the key to report...
            if (line.empty()) {
                throw std::runtime_error{
                    std::format("Did not find expected \"{}\" on line {}", terminator, m_current_line)
                };
            }

            // Is this the end of the key?
            if (line.starts_with(terminator)) {
                return total_consumed;
            }

            // Are we continuing the key?
            if (!line.starts_with(".")) {
                throw std::runtime_error{
                    std::format("Unexpected string \"{}\" in key on line {}",
                        line.substr(0, 8), m_current_line)
                };
            }
            // Otherwise, consume "." and move on to next part of string
            line.remove_prefix(1);
            total_consumed += (trim_leading_whitespace(line) + 1);
        } while (!line.empty());

        // -> "." was followed by nothing
        throw std::runtime_error{
            std::format("Empty key name on line {}", m_current_line)
        };
    }

    void Parser::parse_line_neutral(std::string_view line) {
        // First, skip whitespace if any:
        trim_leading_whitespace(line);

        // Early exit if line is entirely empty
        if (line.empty()) {
            return;
        }

        // Early exit if entire line is a comment
        if (line.starts_with('#')) {
            return;
        }

        // Determine if line defines a [[table array]]
        if (line.starts_with("[[")) {
            line.remove_prefix(2);
            m_current_table_key_stack.clear();
            const auto table_chars_read = parse_qualified_key(line, "]]");
            std::swap(m_current_table_key_stack, m_current_key_stack);
            line.remove_prefix(table_chars_read+2);

            // Line must not have any other content:
            disallow_non_comment_tail(line, "table array definition");

            // Ensure new array element is created
            on_table_array_definition_complete();
            return;
        }

        // Determine if line defines a [table]:
        if (line.starts_with('[')) {
            line.remove_prefix(1);
            m_current_table_key_stack.clear();
            const auto table_chars_read = parse_qualified_key(line, "]");
            std::swap(m_current_table_key_stack, m_current_key_stack);
            line.remove_prefix(table_chars_read+1);

            // Line must not have any other content:
            disallow_non_comment_tail(line, "table definition");

            // Ensure new subtable is created
            on_table_definition_complete();
            return;
        }

        // Otherwise, expect a key-value pair
        on_keyed_value_begin(line);
    }

    void Parser::parse_line_inline_array(std::string_view line) {
        // First, skip whitespace if any:
        trim_leading_whitespace(line);

        // Early exit if line is entirely empty
        if (line.empty()) {
            return;
        }

        // Early exit if entire line is a comment
        if (line.starts_with('#')) {
            return;
        }

        // Otherwise, continue parsing for array values
        on_keyed_value_begin(line);
    }


    void Parser::parse_line_inline_table(std::string_view line) {
        // First, skip whitespace if any:
        trim_leading_whitespace(line);

        // Early exit if line is entirely empty
        if (line.empty()) {
            return;
        }

        // Early exit if entire line is a comment
        if (line.starts_with('#')) {
            return;
        }

        on_keyed_value_begin(line);
    }



    std::pair<bool, std::string_view> Parser::parse_line_ml_string(std::string_view line) {
        // @pre m_state == ParserState::MultilineString

        // Does line contain terminus?
        //auto end_of_str = line.find_first_of("\"\"\""); // XXX:
        const auto end_of_str = find_ending_unescaped_triple_quote(line);
        if (end_of_str != std::string_view::npos) {
            m_current_string += Parser::unescape(line.substr(0, end_of_str), m_current_line);
            line.remove_prefix(end_of_str + 3);
            on_read_value_complete(m_current_string);
            m_state = m_inline_child_stack.empty() ? ParserState::Neutral :
                std::holds_alternative<AnyVector*>(m_inline_child_stack.back()) ?
                    ParserState::InlineArray : ParserState::InlineTable;
            m_expecting_comma = (m_state != ParserState::Neutral);
            return {false, line}; //  String is complete.
        } else {
            m_current_string += Parser::unescape(line, m_current_line);
            m_current_string += m_current_line_ending; // \n or \r\n is part of the string...
            return {true, ""}; // Will continue onto next line...
        }
    }

    std::pair<bool, std::string_view> Parser::parse_line_ml_literal_string(std::string_view line) {
        // @pre m_state == ParserState::MultilineLiteralString

        // Does line contain terminus?
        auto end_of_str = find_ending_triple_literal_quote(line);
        if (end_of_str != std::string_view::npos) {
            m_current_literal_string_length += end_of_str;
            line.remove_prefix(end_of_str + 3);
            on_read_value_complete(std::string(current_literal_string()));
            m_state = m_inline_child_stack.empty() ? ParserState::Neutral :
                std::holds_alternative<AnyVector*>(m_inline_child_stack.back()) ?
                    ParserState::InlineArray : ParserState::InlineTable;
            m_expecting_comma = (m_state != ParserState::Neutral);
            return {false, line}; // String is complete.
        } else {
            m_current_literal_string_length += line.length();
            m_current_literal_string_length += m_current_line_ending.length(); // accommodate \n or \r\n
            return {true, ""}; // String will continue onto next line...
        }
    }

    void Parser::on_keyed_value_begin(std::string_view line) {
        bool continue_loop = false;
        do {
            continue_loop = false;
            trim_leading_whitespace(line);

            // If we are in key-expecting mode, check for this
            if ((m_state == ParserState::Neutral) ||
                (m_state == ParserState::InlineTable && !m_expecting_comma)) {

                // Expecting a key-value pair:
                const auto key_chars_read = parse_qualified_key(line, "=");
                line.remove_prefix(key_chars_read+1);

                // Line *must* have some non-trivial content
                trim_leading_whitespace(line);
                if (line.empty() || line.starts_with('#')) {
                    throw std::runtime_error{
                        std::format("Key at line {} did not assign a value.", m_current_line)
                    };
                }
            }

            std::string_view err_context{};
            if (line.starts_with("\"\"\"")) { // Multi-line string
                err_context = "multi-line string value";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                if (auto [continues_on_new_line, line_updated] = on_ml_string_value_begin(line);
                    continues_on_new_line) {
                    // @post next_line == ""
                    return; // Value not finished, but line complete!
                } else {
                    line = line_updated;
                }
            } else if (line.starts_with("'''")) { // Multi-line literal string
                err_context = "multi-line literal string value";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                if (auto [continues_on_new_line, line_updated] = on_ml_literal_string_value_begin(line);
                    continues_on_new_line) {
                    return; // Value not finished, but line complete!
                } else {
                    line = line_updated;
                }
            } else if (line.starts_with('"')) { // Inline string
                err_context = "string value";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                line = on_string_value_begin(line);
            } else if (line.starts_with('\'')) { // Inline literal string
                err_context = "literal string value";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                line = on_literal_string_value_begin(line);
            } else if (line.starts_with('[')) {
                trim_leading_whitespace(line);
                line.remove_prefix(1);
                on_array_begin();
            }  else if (line.starts_with("]")) {
                line.remove_prefix(1);
                on_array_complete();
            } else if (line.starts_with('{')) {
                line.remove_prefix(1);
                on_inline_table_begin();
            } else if (line.starts_with('}')) {
                line.remove_prefix(1);
                on_inline_table_complete();
            } else if (line.starts_with(",")) {
                // Array item separator
                if (!m_expecting_comma) {
                    throw std::runtime_error{
                        std::format("Unexpected comma on line {}.", m_current_line)
                    };
                }
                line.remove_prefix(1);
                m_expecting_comma = false;
            } else if (line.starts_with("true")) {
                err_context =  "bool value \"true\"";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                line.remove_prefix(4);
                on_read_value_complete(true);
            } else if (line.starts_with("false")) {
                err_context = "bool value \"false\"";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                line.remove_prefix(5);
                on_read_value_complete(false);
            } else if (line.starts_with("0x")) {
                err_context = "hexadecimal integer";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                line.remove_prefix(2);
                line = on_parse_int_begin(line, 16);
            } else if (line.starts_with("0o")) {
                err_context = "octal integer";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                line.remove_prefix(2);
                line = on_parse_int_begin(line, 8);
            } else if (line.starts_with("0b")) {
                err_context = "binary integer";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                line.remove_prefix(2);
                line = on_parse_int_begin(line, 2);
            } else if (line.starts_with("inf")) {
                err_context = "double value \"inf\"";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                line.remove_prefix(3);
                on_read_value_complete(std::numeric_limits<double>::infinity());
            } else if (line.starts_with("+inf")) {
                err_context = "double value \"+inf\"";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                line.remove_prefix(4);
                on_read_value_complete(std::numeric_limits<double>::infinity());
            } else if (line.starts_with("-inf")) {
                err_context = "double value \"-inf\"";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                line.remove_prefix(4);
                on_read_value_complete(-std::numeric_limits<double>::infinity());
            } else if (line.starts_with("nan")) {
                err_context = "double value \"nan\"";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                line.remove_prefix(3);
                on_read_value_complete(std::numeric_limits<double>::quiet_NaN());
            } else if (line.starts_with("+nan")) {
                err_context = "double value \"+nan\"";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                line.remove_prefix(4);
                on_read_value_complete(std::numeric_limits<double>::quiet_NaN());
            } else if (line.starts_with("-nan")) {
                err_context = "double value \"-nan\"";
                assert_comma_not_expected(m_expecting_comma, m_current_line, err_context);
                line.remove_prefix(4);
                on_read_value_complete(-std::numeric_limits<double>::quiet_NaN());
            } else {
                assert_comma_not_expected(m_expecting_comma, m_current_line, "value");
                if (m_expecting_comma) {
                    throw std::runtime_error{
                        std::format("A comma was expected before the content on line {}.", m_current_line)
                    };
                }

                std::size_t consumed_reading_datetime;
                const auto val_as_datetime = DateParser{}(line, &consumed_reading_datetime);
                if (const auto * parsed_datetime = std::get_if<DateTime>(&val_as_datetime);
                        parsed_datetime) {
                    line.remove_prefix(consumed_reading_datetime);
                    err_context = "date-time value";
                    on_read_value_complete(*parsed_datetime);
                } else if (const auto * parsed_date = std::get_if<Date>(&val_as_datetime);
                        parsed_date) {
                    line.remove_prefix(consumed_reading_datetime);
                    err_context = "date value";
                    on_read_value_complete(*parsed_date);
                } else if (const auto * parsed_time = std::get_if<Time>(&val_as_datetime);
                        parsed_time) {
                    line.remove_prefix(consumed_reading_datetime);
                    err_context = "time value";
                    on_read_value_complete(*parsed_time);
                } else if (const auto * parsed_offset_datetime = std::get_if<OffsetDateTime>(&val_as_datetime);
                        parsed_offset_datetime) {
                    line.remove_prefix(consumed_reading_datetime);
                    err_context = "offset date-time value";
                    on_read_value_complete(*parsed_offset_datetime);
                } else {
                    // Decide whether to parse as integer or floating point:
                    const auto definitive_number_end = std::min(line.find_first_not_of("+-_0123456789.eE"), line.length());
                    const auto number_str = line.substr(0, definitive_number_end);
                    if (number_str.find_first_of(".eE") == std::string_view::npos) {
                        line = on_parse_int_begin(line, 10);
                        err_context = "integer value";
                    } else {
                        line = on_parse_double_begin(line);
                        err_context = "double value";
                    }
                }

                // TODO: Check for required value (but non-provided)
            }

            trim_leading_whitespace(line);

            // Finish parsing line if empty, or only comment remaining...
            if (line.empty() || line.starts_with('#')) {
                return;
            }

            // If defining an array, we continue if there's a comma.
            if ((m_state == ParserState::InlineArray) || (m_state == ParserState::InlineTable)) {
                // Eagerly remove comma:
                if (line.starts_with(',')) {
                    if (m_expecting_comma) {
                        m_expecting_comma = false;
                        line.remove_prefix(1);
                        trim_leading_whitespace(line);
                    } else {
                        throw std::runtime_error{
                            std::format("Unexpected comma found after {} on line {}.",  err_context, m_current_line)
                        };
                    }
                }
                continue_loop = !line.empty() && !line.starts_with('#');
                continue;
            }

            // Otherwise, we should not have any further characters here
            throw std::runtime_error{
                std::format("Unexpected characters \"{}{}\" found after {} on line {}.",
                    line.substr(0, 80),
                    line.length() <= 80 ? "" : "...",
                    err_context,
                    m_current_line)
            };

        } while (continue_loop); // XXX: Allow for repetition
    }

    std::pair<bool, std::string_view> Parser::on_ml_string_value_begin(std::string_view line) {
        line.remove_prefix(3); // """
        m_state = ParserState::MultilineString;
        m_current_string = "";

        // If immediately followed by new line, we elide:
        if (line.empty()) {
            return {true, ""}; // Continue onto next line...
        }

        // Otherwise, consume the rest of this line as if it were part of a string:
        return parse_line_ml_string(line);
    }

    std::pair<bool, std::string_view> Parser::on_ml_literal_string_value_begin(std::string_view line) {
        line.remove_prefix(3); // '''
        m_state = ParserState::MultilineLiteralString;

        m_current_literal_string_start = (line.data() - m_input_file.data());
        m_current_literal_string_length = 0;

        // If immediately followed by new line, we elide:
        if (line.empty()) {
            m_current_literal_string_start += m_current_line_ending.length();
            return {true, ""}; // Continue onto next line...
        }

        // Otherwise, consume the rest of this line as if it were part of a literal string:
        return parse_line_ml_literal_string(line);
    }

    std::string_view Parser::on_string_value_begin(std::string_view line) {
        line.remove_prefix(1); // "
        const auto end_of_line = find_first_unescaped_quote(line);
        if (end_of_line == std::string_view::npos) {
            throw(std::runtime_error{
               std::format("End quote for string not found on line {}", m_current_line)
            });
        }
        m_current_string = Parser::unescape(line.substr(0, end_of_line), m_current_line);
        line.remove_prefix(end_of_line+1);

        on_read_value_complete(m_current_string);
        return line;
    }

    std::string_view Parser::on_literal_string_value_begin(std::string_view line) {
        line.remove_prefix(1); // '
        m_current_literal_string_start = (line.data() - m_input_file.data());

        const auto end_of_line = line.find_first_of('\'');
        if (end_of_line == std::string_view::npos) {
            throw(std::runtime_error{
               std::format("End quote for literal string not found on line {}", m_current_line)
            });
        }
        m_current_literal_string_length = end_of_line;
        line.remove_prefix(m_current_literal_string_length+1);

        on_read_value_complete(std::string{current_literal_string()});
        return line;
    }

    std::string_view Parser::on_parse_int_begin(std::string_view line, const int base) {
        auto [next_integer_str, skip] = extract_integer_string(line, base);
        line.remove_prefix(skip);

        std::int64_t value;
        const char * str_begin = next_integer_str.data();;
        const char * str_end = str_begin + next_integer_str.length();
        const auto result = std::from_chars(str_begin, str_end, value, base);
        if (result.ec != std::errc() || result.ptr != str_end) {
            throw(std::runtime_error{
                std::format("Could not parse integer on line {}.", m_current_line)
            });
        }

        on_read_value_complete(value);
        return line;
    }

    std::string_view Parser::on_parse_double_begin(std::string_view line) {
        auto [next_integer_str, skip] = extract_double_string(line);
        line.remove_prefix(skip);

        double value;
        const char * str_begin = next_integer_str.data();;
        const char * str_end = str_begin + next_integer_str.length();
        const auto result = std::from_chars(str_begin, str_end, value);
        if (result.ec != std::errc() || result.ptr != str_end) {
            throw(std::runtime_error{
                std::format("Could not parse double on line {}.", m_current_line)
            });
        }
        on_read_value_complete(value);
        return line;
    }

    void Parser::on_read_value_complete(AnyValue value) {
        if (m_expecting_comma) {
            throw std::runtime_error{
                std::format("Unexpected value on line {} (a comma was expected)", m_current_line)
            };
        }

        if (m_inline_child_stack.empty()) { // Adding to a table directly
            auto [table, key] = instantaneous_table_key();
            table->add_value(key, std::move(value));
            m_expecting_comma = false;
        } else { // Otherwise, push to back of current array
            auto child_stack_top_variant = m_inline_child_stack.back();
            if (auto top_array_pp = std::get_if<AnyVector*>(&child_stack_top_variant); top_array_pp != nullptr) {
                auto top_array_ptr = *top_array_pp;
                top_array_ptr->push_back(std::move(value));
            } else {

                auto top_table_ptr = std::get<Table*>(child_stack_top_variant);
                Table * insertion_ptr = top_table_ptr;
                if (m_current_key_stack.size() > 1) {
                    insertion_ptr = &(top_table_ptr->establish_subtable_recursive(m_current_key_stack.begin(), m_current_key_stack.end() - 1));
                }
                insertion_ptr->add_value(m_current_key_stack.back(), std::move(value));
            }

            m_expecting_comma = true;
        }
    }

    void Parser::on_array_begin() {
        if (m_expecting_comma) {
            throw std::runtime_error{
                std::format("Unexpected array on line {} (comma was expected).", m_current_line)
            };
        }
        if (m_inline_child_stack.empty()) {
            auto [table, key] = instantaneous_table_key();
            auto& next_array = std::get<AnyVector>(table->add_value(key, AnyVector{}));
            m_inline_child_stack.push_back(&next_array);
        } else {
            struct PushVecVisitor {
                Parser * parser;
                void operator()(AnyVector * const last_vector) const { // Add vector to vector
                    auto& next_array = std::get<AnyVector>(last_vector->push_back(AnyVector{}));
                    parser->m_inline_child_stack.push_back(&next_array);
                }
                void operator()(Table * const last_table) const { // Add vector to table
                    // @pre !parser->m_current_key_stack.empty()
                    Table * insertion_table = last_table;
                    if (parser->m_current_key_stack.size() > 1) {
                        insertion_table = &(last_table->establish_subtable_recursive(parser->m_current_key_stack.begin(), parser->m_current_key_stack.end() - 1));
                    }
                    auto& next_array = std::get<AnyVector>(insertion_table->add_value(parser->m_current_key_stack.back(), AnyVector{}));
                    parser->m_inline_child_stack.push_back(&next_array);
                }
            };
            std::visit(PushVecVisitor{this}, m_inline_child_stack.back());
        }

        // Update states
        m_expecting_comma = false; // [ is never followed directly by a comma
        m_state = ParserState::InlineArray;
    }

    void Parser::on_array_complete() {
        // NB: m_expecting_comma is okay true /false here, as trailing `,` in array is optional.
        // Empty stack cannot be popped:
        if (m_inline_child_stack.empty()) {
            throw std::runtime_error{
                std::format("Unexpected array end `]` on line {}", m_current_line)
            };
        }

        // Wrong terminus cannot be popped:
        if (!std::holds_alternative<AnyVector*>(m_inline_child_stack.back())) {
            throw std::runtime_error{
                std::format("Unexpected array end `]` on line {} (`}}` was expected).", m_current_line)
            };
        }

        // Go up a level
        m_inline_child_stack.pop_back();

        // Set states
        if (m_inline_child_stack.empty()) {
            m_expecting_comma = false;
            m_state = ParserState::Neutral;
        } else {
            m_expecting_comma = true;
            m_state = std::holds_alternative<AnyVector*>(m_inline_child_stack.back())
                ? ParserState::InlineArray
                : ParserState::InlineTable;
        }
    }

    void Parser::on_inline_table_begin() {
        if (m_expecting_comma) {
            throw std::runtime_error{
                std::format("Unexpected array on line {} (comma was expected).", m_current_line)
            };
        }
        if (m_inline_child_stack.empty()) {
            auto [table, key] = instantaneous_table_key();
            auto& next_table = table->establish_subtable(key);
            m_inline_child_stack.push_back(&next_table);

            //auto& next_array = std::get<AnyVector>(table->add_value(key, AnyVector{}));
            //m_inline_child_stack.push_back(&next_array);
        } else {
            struct PushTableVisitor {
                Parser * parser;
                Table* operator()(AnyVector * const last_vector) { // Add table to vector
                    auto& last_table = last_vector->push_back(std::make_unique<Table>());
                    return &last_table;
                }
                Table* operator()(Table * const last_table) { // Add vector to table
                    // @pre !parser->m_current_key_stack.empty()
                    bool was_true_insertion{};
                    Table& inserted_table = last_table->establish_subtable_recursive(
                        parser->m_current_key_stack.begin(), parser->m_current_key_stack.end(), &was_true_insertion
                        );
                    if (!was_true_insertion) {
                        throw std::runtime_error{
                            std::format(
                                "Could not create inline table on line {}, as a table with the requested name was already defined.",
                                parser->m_current_line
                            )
                        };
                    }
                    return &inserted_table;
                }
            };

            auto * new_table = std::visit(PushTableVisitor{this}, m_inline_child_stack.back());
            m_inline_child_stack.push_back(new_table);
        }

        // Update states
        m_expecting_comma = false; // { is never followed directly by a comma
        m_state = ParserState::InlineTable;
    }


    void Parser::on_inline_table_complete() {
        // NB: m_expecting_comma is okay true /false here, as trailing `,` in array is optional.
        // Empty stack cannot be popped:
        if (m_inline_child_stack.empty()) {
            throw std::runtime_error{
                std::format("Unexpected inline table end `}}` on line {}.", m_current_line)
            };
        }

        // Seal table, or error if not table
        if (Table** table_ptr = std::get_if<Table*>(&m_inline_child_stack.back()); table_ptr != nullptr) {
            (*table_ptr)->close();
        } else {
            throw std::runtime_error{
                std::format("Unexpected inline table end `}}` on line {} (`]` was expected).", m_current_line)
            };
        }


        // Go up a level
        m_inline_child_stack.pop_back();

        // Set states
        if (m_inline_child_stack.empty()) {
            m_expecting_comma = false;
            m_state = ParserState::Neutral;
        } else {
            m_expecting_comma = true;
            m_state = std::holds_alternative<AnyVector*>(m_inline_child_stack.back())
                ? ParserState::InlineArray
                : ParserState::InlineTable;
        }
    }

    void Parser::disallow_non_comment_tail(std::string_view line, const std::string_view err_context) {
        trim_leading_whitespace(line);
        if (!line.empty() && line.at(0) != '#') {
            throw(std::runtime_error{
                std::format("Unexpected characters \"{}{}\" found after {} on line {}.",
                    line.substr(0, 80),
                    line.length() <= 80 ? "" : "...",
                    err_context,
                    m_current_line)
            });
        }
    }

    void Parser::on_table_definition_complete() {
        m_current_global_table->close();
        if (m_current_table_key_stack.empty()) { [[unlikely]]
            throw(std::runtime_error{"Table key stack was unexpectedly empty."});
        }
        auto& table = m_root_table->establish_subtable_recursive(
            m_current_table_key_stack.begin(), m_current_table_key_stack.end()
            );
        m_current_global_table = &table;
    }

    void Parser::on_table_array_definition_complete() {
        m_current_global_table->close();

        if (m_current_table_key_stack.empty()) { [[unlikely]]
            throw(std::runtime_error{"Table key stack was unexpectedly empty."});
        }

        auto& table = m_root_table->establish_subtable_in_array_recursive(
                m_current_table_key_stack.begin(),
                m_current_table_key_stack.end() - 1,
                m_current_table_key_stack.back()
            );

        // Reset state trackers
        m_current_global_table = &table;
    }

    std::pair<Table *, std::string_view> Parser::instantaneous_table_key() {
        if (m_current_key_stack.empty()) { [[unlikely]]
            throw(std::runtime_error{"Key stack was unexpectedly empty."});
        }

        auto * table = m_current_global_table;
        if (m_current_key_stack.size() > 1) {
            table = &(table->establish_subtable_recursive(m_current_key_stack.begin(), m_current_key_stack.end() - 1));
        }
        return {table, std::string_view{m_current_key_stack.back()}};
    }
};
