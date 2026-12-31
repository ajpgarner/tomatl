/**
 * @file any_vector.cpp
 * @brief Implementation of parsed output AnyVector type.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 28/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

module tomatl;

import std;

namespace TOMatL {
    AnyVector::AnyVector() noexcept = default;

    AnyVector::~AnyVector() noexcept {
        for (const auto * table : m_tables) {
            delete table;
        }
        m_tables.clear();
        // ~ m_values
    }

    AnyValue& AnyVector::push_back(AnyValue val) {
        if (std::holds_alternative<TableIdx>(val)) { [[unlikely]]
             throw std::logic_error("Cannot manually push a TableIdx to AnyVector.");
         }
        return m_values.emplace_back(std::move(val));
    }

    Table& AnyVector::push_back(std::unique_ptr<Table> table) {
        auto * table_ptr = m_tables.emplace_back(table.release());
        const auto idx = m_tables.size() - 1;
        m_values.emplace_back(TableIdx{idx});
        return *table_ptr;
    }

    template<> Table& AnyVector::at<Table>(const std::size_t index) {
        auto& variant = m_values.at(index);
        if (auto idx_ptr = std::get_if<TableIdx>(&variant); idx_ptr != nullptr) {
            return *m_tables[idx_ptr->idx]; // In range, so long as we control who pushes TableIdx to vector.
        }
        throw std::runtime_error{std::format("Element at index {} was not of expected type.", index)};
    }

    template<> [[nodiscard]] const Table& AnyVector::at<Table>(const std::size_t index) const {
        auto& variant = m_values.at(index);
        if (auto idx_ptr = std::get_if<TableIdx>(&variant); idx_ptr != nullptr) {
            return *m_tables[idx_ptr->idx]; // In range, so long as we control who pushes TableIdx to vector.
        }
        throw std::runtime_error{std::format("Element at index {} was not of expected type.", index)};
    }
}