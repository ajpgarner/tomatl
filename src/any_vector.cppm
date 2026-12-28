/**
 * @file any_vector.cppm
 * @brief Vector, that contains anything parseable from TOML.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 28/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

export module tomatl:any_vector;
import std;

export namespace TOMatL {

    class Table;

    /// @brief Reference to a table, if part of an AnyVector
    struct TableIdx {
        std::size_t idx;
    };

    class AnyVector;

    /// @brief Represents an object with dynamic type.
    /// Produced by parsing TOML
    using AnyValue = std::variant<
         std::string,
         bool,
         std::int64_t,
         double,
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
            auto& variant = m_values[index];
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
            auto& variant = m_values[index];
            if (const auto val_ptr = get_if<expected>(&variant); val_ptr) {
                return *val_ptr;
            }
            throw std::runtime_error{std::format("Element at index {} was not of expected type.", index)};
        }
        [[nodiscard]] constexpr bool empty() const noexcept { return m_values.empty(); }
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

}