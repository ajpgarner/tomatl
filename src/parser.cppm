/**
 * @file parser.cppm
 * @brief A simple TOML parser.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 22/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

export module tomatl:parser;

import std;
import :values;
import :errors;
import :number_parser;

export namespace TOMatL {

    class Parser {
    private:
        enum struct ParserState {
            Neutral,
            MultilineString,
            MultilineLiteralString,
            InlineArray,
            InlineTable
        };

        using InlineChildPtr = std::variant<AnyVector*, Table*>;

        struct OnDateParseVisitor {
            Parser* parser;
            template <typename T>
            bool operator()(T&& value) const {
                parser->on_read_value_complete(std::forward<T>(value));
                return true;
            }

            bool operator()(DateParser::DidNotParse&&) const { return false; }
        };

        struct OnNumberParseVisitor {
            Parser* parser;
            template <typename T>
            bool operator()(T&& value) const {
                parser->on_read_value_complete(std::forward<T>(value));
                return true;
            }
            bool operator()(NumberParser::DidNotParse&&) const { return false; }
        };

    public:
        explicit Parser(std::string_view file_data);

        /// @brief Gets result of parse.
        /// Returns an owning unique-ptr of the parsed table.
        inline std::unique_ptr<Table> operator()() noexcept {
            return std::move(this->m_root_table);
        }

        /// @brief Reads the next defined key in `block`.
        /// @throws if a valid key could not be read.
        /// @return std::pair with the extracted key, and the amount of block consumed.
        /// @pre Preceding whitespace of `block` must have been trimmed
        [[nodiscard]] static std::pair<std::string, std::size_t>
        read_next_key(std::string_view block, std::size_t line_number);

        /// @brief Parses block as a string, converting escape sequences to their byte codes.
        static std::string unescape(std::string_view block, std::size_t line_number);

        /// @brief Consumes the first integer encountered in `line` (in appropriate base).
        /// Returns a parsable integer string, and the number of characters from line consumed.
        [[nodiscard]] static std::pair<std::string, std::size_t> extract_integer_string(std::string_view line, std::size_t base);

        /// @brief Consumes the first double encountered in `line` (in appropriate base).
        /// Returns a parsable double string, and the number of characters from line consumed.
        [[nodiscard]] static std::pair<std::string, std::size_t> extract_double_string(std::string_view line);

    private:
        void parse();
        void parse_line(std::string_view line);
        void parse_line_neutral(std::string_view line);
        void parse_line_inline_array_or_table(std::string_view line);

        /// @brief Main parsing loop.
        /// Usually looking for `key = value` (general, or in tables) or `value` (in array).
        /// @pre `line` must not contain line breaks.
        void parse_loop(std::string_view line);

        /// @brief Continues the parsing of a multi-line string.
        /// @pre State is MultilineString or MultilineLiteralString
        /// @return First: True if state is still Multiline[Literal]String; Second: remainder of line after parse (or "")
        std::pair<bool, std::string_view> parse_line_ml_string(std::string_view line);

        /// @brief Continues inline array/table parse following the closing of a multi-line string.
        /// @pre State was in one of MultilineString or MultilineLiteralString, and just transitioned into one of
        ///      InlineArray or InlineTable or Neutral
        /// @pre If in Neutral, line must be effectively empty.
        void parse_ml_string_tail(std::string_view line, std::string_view error_context);


        /// @brief Readers from line into `m_current_key_stack`.
        /// @param line The line beginning with a (possibly qualified) key.
        /// @param terminator The sequence indicating that a key is ending (usually `=`; sometimes `]`).
        std::string_view::size_type parse_qualified_key(std::string_view line, std::string_view terminator);

        /// @brief If line contains a comment or nothing at all, do nothing. Otherwise, throw an error
        void disallow_non_comment_tail(std::string_view line, std::string_view err_context);

        /// @brief Gets current literal string being parsed.
        [[nodiscard]] constexpr std::string_view current_literal_string() const noexcept {
            if (m_current_literal_string_start == std::string_view::npos) {
                return "";
            }
            return m_input_file.substr(m_current_literal_string_start, m_current_literal_string_length);
        }

        constexpr void reset_current_literal_string() noexcept {
            m_current_literal_string_start = std::string_view::npos;
            m_current_literal_string_length = 0;
            m_literal_string_start_line = std::string_view::npos;
        }



        std::pair<bool, std::string_view> on_ml_string_begin(std::string_view line, bool literal);

        std::string_view on_string_value_begin(std::string_view line, bool literal);

        std::string_view on_parse_int_begin(std::string_view line, int base);
        std::string_view on_parse_double_begin(std::string_view line);

        void on_table_definition_complete();
        void on_table_array_definition_complete();

        void on_read_value_complete(AnyValue value);

        void on_array_begin();
        void on_array_complete();

        void on_inline_table_begin();
        void on_inline_table_complete();

        template<typename... Args>
        [[noreturn]] void parse_error(std::string what, Args... args) const {
            throw ParseError(m_current_line, what, std::forward<Args>(args)...);
        }

        std::pair<Table *, std::string_view> instantaneous_table_key();

    private:
        // Input
        std::string_view m_input_file;

        // Parser states
        ParserState m_state = ParserState::Neutral;

        std::size_t m_current_line = 0;

        std::vector<std::string> m_current_key_stack; //!< The last read key (inline)
        std::vector<std::string> m_current_table_key_stack; //!< The key declared by the [ ] or [[ ]] context

        std::vector<InlineChildPtr> m_inline_child_stack;
        bool m_expecting_comma = false;

        std::string_view::size_type m_current_literal_string_start = std::string_view::npos;
        std::string_view::size_type m_current_literal_string_length = 0;
        std::size_t m_literal_string_start_line = std::string_view::npos; //!< First line of literal string (excluding initial skip)

        std::string_view m_current_line_ending;

        Table * m_current_global_table = nullptr; //!< The last table defined in top-level scope (e.g. via [ ] or [[ ]])

        // Parsed output:
        std::unique_ptr<Table> m_root_table;
    };



}
