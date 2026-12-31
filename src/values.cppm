/**
 * @file values.cppm
 * @brief Structures for parsed TOML data (partition `:values`).
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 26/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

export module tomatl:values;

import std;
import :date_parser;

export namespace TOMatL {

    class Table;
    class TableArray;
    class AnyVector;

    /// @brief Reference to a table, when part of an AnyVector
    struct TableIdx {
        std::size_t idx;
    };

    /// @brief Represents an object with dynamic type.
    /// Produced by parsing TOML.
    using AnyValue = std::variant<
         std::string,
         bool,
         std::int64_t,
         double,
         OffsetDateTime,
         DateTime,
         Date,
         Time,
         TableIdx, // Not valid for singular values; may appear in AnyVector
         AnyVector
    >;

    /// @brief Represents a vector of objects of dynamic type.
    /// Produced by parsing TOML
    class AnyVector {
    public:
        AnyVector() noexcept;
        AnyVector(const AnyVector& rhs) = delete;
        constexpr AnyVector(AnyVector&& rhs) noexcept {
            swap(*this, rhs);
        }

        ~AnyVector() noexcept;

        AnyVector& operator=(const AnyVector& rhs) = delete;
        constexpr AnyVector& operator=(AnyVector&& rhs) noexcept {
            swap(*this, rhs);
            return *this;
        }

        /// @brief Adds a value to the back of the vector.
        /// @param val The value to add.
        /// @pre val must not hold a TableIdx (push an owning pointer to Table instead).
        AnyValue& push_back(AnyValue val);

        /// @brief Adds a subtable to the back of the vector
        /// @param table An owning pointer to the table inserted (takes ownership).
        Table& push_back(std::unique_ptr<Table> table);

        /// @brief Gets a typed value at index.
        /// @tparam expected The variant expected at the nominated index.
        /// @param index The index within the vector.
        /// @return Reference to the requested object.
        template<typename expected>
        [[nodiscard]] constexpr expected& at(const std::size_t index) {
            auto& variant = m_values.at(index);
            if (auto val_ptr = get_if<expected>(&variant); val_ptr) {
                return *val_ptr;
            }
            throw std::runtime_error{std::format("Element at index {} was not of expected type.", index)};
        }

        /// @brief Gets a constant typed value at index.
        /// @tparam expected The variant expected at the nominated index.
        /// @param index The index within the vector.
        /// @return Reference to the requested object.
        template<typename expected>
        [[nodiscard]] constexpr const expected& at(const std::size_t index) const {
            auto& variant = m_values.at(index);
            if (const auto val_ptr = get_if<expected>(&variant); val_ptr) {
                return *val_ptr;
            }
            throw std::runtime_error{std::format("Element at index {} was not of expected type.", index)};
        }

        /// @brief True if AnyVector has no elements.
        [[nodiscard]] constexpr bool empty() const noexcept { return m_values.empty(); }

        /// @brief The number of elements in the AnyVector.
        [[nodiscard]] constexpr std::size_t size() const noexcept { return m_values.size(); }

        friend constexpr void swap(AnyVector& lhs, AnyVector& rhs) noexcept {
            using std::swap;
            swap(lhs.m_values, rhs.m_values);
            swap(lhs.m_tables, rhs.m_tables);
        }

    private:
        std::vector<AnyValue> m_values{};
        std::vector<Table*> m_tables{};
    };

    template<> [[nodiscard]] TableIdx& AnyVector::at<TableIdx>(std::size_t index) = delete;
    template<> [[nodiscard]] const TableIdx& AnyVector::at<TableIdx>(std::size_t index) const = delete;

    template<> [[nodiscard]] Table& AnyVector::at<Table>(std::size_t index);
    template<> [[nodiscard]] const Table& AnyVector::at<Table>(std::size_t index) const;


    /// @brief Represents an array of tables, as held in another table.
    /// @see also AnyVector, which admits an anonymous array of tables.
    class TableArray {
    public:
        /// @brief Creates a new table at the back of the array.
        Table& emplace_back();

        [[nodiscard]] constexpr Table& operator[](const std::size_t index) {
            return *m_subtables.at(index);
        }
        [[nodiscard]] constexpr const Table& operator[](const std::size_t index) const {
            return *m_subtables.at(index);
        }
        [[nodiscard]] std::size_t size() const noexcept { return m_subtables.size(); }
        [[nodiscard]] bool empty() const noexcept { return m_subtables.empty(); }

        /// @pre Table array must have at least one table.
        [[nodiscard]] Table& back() noexcept { return *m_subtables.back(); }

        /// @pre Table array must have at least one table.
        [[nodiscard]] const Table& back() const noexcept { return *m_subtables.back(); }

    private:
        std::vector<std::unique_ptr<Table>> m_subtables;
    };

    /// @brief A parsed table of values.
    class Table {
    private:
        template<typename T, typename Self>
        using like_const_t = std::conditional_t<std::is_const_v<Self>, const T, T>;

    public:

        /// @brief Gets a reference to value of type `value_type` at the selected key.
        template<typename value_type, typename Self>
        like_const_t<value_type, Self>& get(this Self& self, const std::string_view key) {
            // Check KV is defined
            auto key_value_iter = self.m_key_values.find(key);
            if (key_value_iter == self.m_key_values.end()) {
                // Otherwise, fail and throw:
                self.throw_value_not_found(key);
            }

            // Get value if variant is of appropriate type
            auto* value = std::get_if<value_type>(&key_value_iter->second);
            if (!value) {
                throw std::runtime_error{
                    std::format("Key \"{}\" was found, but was not of the expected type.", key)
                };
            }
            return *value;
        }

        /// @brief Gets a reference to the subtable at the selected key
        template<std::same_as<Table> value_type, typename Self>
        like_const_t<Table, Self>& get(this Self& self, const std::string_view key) {
            // Try to get subtable:
            if (auto subtable_iter = self.m_subtables.find(key); subtable_iter != self.m_subtables.end()) {
                return *(subtable_iter->second.get());
            }

            // Otherwise, try to get the last element of a subtable array:
            if (auto subtable_array_iter = self.m_array_subtables.find(key);
                subtable_array_iter != self.m_array_subtables.end()) {
                if (auto& st_array = subtable_array_iter->second; !st_array.empty()) {
                    return st_array.back();
                }
            }

            // Otherwise, fail and throw:
            self.throw_subtable_not_found(key);
        }

        // Gets a table array object at the selected key.
        template<std::same_as<TableArray> value_type, typename Self>
        like_const_t<TableArray, Self>& get(this Self& self, const std::string_view key) {
            // Try to get subtable array:
            if (auto subtable_array_index = self.m_array_subtables.find(key);
                subtable_array_index != self.m_array_subtables.end()) {
                return subtable_array_index->second;
            }

            // Otherwise, fail and throw:
            self.throw_subtable_array_not_found(key);
        }

        /// @brief Descend through subtables.
        /// If any subkey correspond to a subtable array, the last element thereof is transversed.
        template<typename Self, typename key_iter_t>
        like_const_t<Table, Self>& get_subtable_recursive(this Self& self, key_iter_t iter, const key_iter_t end) {
            like_const_t<Table, Self> * selected = &self;
            for (; iter != end; ++iter) {
                const std::string_view key(*iter);
                selected = &selected->template get<Table>(key);
            }
            return *selected;
        }

        /// @brief Creates a key/value pair.
        /// @pre There must be no other subtable or key with the same name.
        /// @pre AnyValue must not be a TableIdx (this must be added via establish_subtable).
        AnyValue& add_value(std::string_view key, AnyValue value);

        /// @brief Gets an existing subtable array, or adds one if it does not exist
        TableArray& establish_subtable_array(std::string_view key);

        /// @brief Gets an existing subtable, or adds one if it does not exist.
        /// @param key The key to insert the table under
        /// @param did_insertion (optional), out-param, writes `true` if the table was inserted (`false` otherwise).
        /// If key identifies an array, gets the last element thereof.
        Table& establish_subtable(std::string_view key, bool * did_insertion = nullptr);

        /// @brief Creates an empty subtable with the requested key name in an array.
        inline Table& add_subtable_in_array(const std::string_view key) {
            auto& table_array = establish_subtable_array(key);
            return table_array.emplace_back();
        }

        /// @brief Descend through subtables, creating if missing.
        /// @pre Final element of key must *not* indicate a table array.
        /// @param iter The first element of the key
        /// @param end  One past the end of the final element of the key
        /// @param did_insertion (optional), out-param, writes `true` if final table was inserted (`false` otherwise).
        /// @return Reference to the (possibly newly) added subtable.
        template<typename key_iter_t>
        Table& establish_subtable_recursive(key_iter_t iter, const key_iter_t end, bool * did_insertion = nullptr) {
            auto* selected = this;
            for (; iter!=end; ++iter) {
                const std::string_view key(*iter);
                selected = &selected->establish_subtable(key, did_insertion);
            }
            return *selected;
        }

        /// @brief Descend through subtables, creating if missing, then create element in subtable array for final key.
        template<typename key_iter_t>
        Table& establish_subtable_in_array_recursive(key_iter_t iter, const key_iter_t end, std::string_view elem_key) {
            auto& outer_table = establish_subtable_recursive(iter, end);
            return outer_table.add_subtable_in_array(elem_key);
        }

        /// @brief Gets number of key-value pairs associated with this table.
        /// Does not include values in subtables.
        [[nodiscard]] constexpr std::size_t value_entry_count() const noexcept { return m_key_values.size(); }

        /// @brief Gets number of direct subtables this table has.
        /// Does not recurse through child tables.
        [[nodiscard]] constexpr std::size_t subtable_count() const noexcept { return m_subtables.size(); }

        /// @brief Gets number of array subtables this table has.
        /// Does not recurse through child tables.
        [[nodiscard]] constexpr std::size_t subtable_array_count() const noexcept { return m_array_subtables.size(); }

        /// @brief True if table has absolutely no children.
        [[nodiscard]] constexpr bool empty() const noexcept {
            return m_key_values.empty() && m_subtables.empty() && m_array_subtables.empty();
        }

        /// @brief Signals that no further key-values may be added to this table.
        void close() noexcept { m_closed = true; }

        /// @brief True if no further key-values can be added to this table.
        [[nodiscard]] bool closed() const noexcept { return m_closed; }

    private:
        [[noreturn]] void throw_subtable_not_found(std::string_view key) const;

        [[noreturn]] void throw_subtable_array_not_found(std::string_view key) const;

        [[noreturn]] void throw_value_not_found(std::string_view key) const;

        [[nodiscard]] constexpr bool check_unique(const std::string_view key) const noexcept {
            return !m_key_values.contains(key) && !m_subtables.contains(key) && !m_array_subtables.contains(key);
        }

        std::map<std::string, AnyValue, std::less<>> m_key_values;
        std::map<std::string, std::unique_ptr<Table>, std::less<>> m_subtables;
        std::map<std::string, TableArray, std::less<>> m_array_subtables;
        bool m_closed = false;
    };


    constexpr std::string_view value_name(const AnyValue& val) noexcept {
        struct ValueNameVisitor {
            constexpr std::string_view operator()(const std::string&) const noexcept { return "string"; }
            constexpr std::string_view operator()(const bool&) const noexcept { return "bool"; }
            constexpr std::string_view operator()(const std::int64_t&) const noexcept { return "integer"; }
            constexpr std::string_view operator()(const double&) const noexcept { return "float"; }
            constexpr std::string_view operator()(const OffsetDateTime&) const noexcept { return "offset date-time"; }
            constexpr std::string_view operator()(const DateTime&) const noexcept { return "local date-time"; }
            constexpr std::string_view operator()(const Date&) const noexcept { return "local date"; }
            constexpr std::string_view operator()(const Time&) const noexcept { return "local time"; }
            constexpr std::string_view operator()(const TableIdx&) const noexcept { return "inline table"; }
            constexpr std::string_view operator()(const AnyVector&) const noexcept { return "array"; }
        };
        return std::visit(ValueNameVisitor{}, val);
    }

}


