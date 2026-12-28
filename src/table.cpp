/**
 * @file table.cpp
 * @brief Implementation for parsed output Table type.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 26/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */

module tomatl;

import std;

namespace TOMatL {
    AnyValue& Table::add_value(std::string_view key, AnyValue value) {
        if (m_closed) { [[unlikely]]
            throw std::runtime_error{
                std::format("Value with key \"{}\" can not be added, because table is already closed.", key)
            };
        }
        if (!check_unique(key)) {
            throw std::runtime_error{
                std::format("Table already contains a key \"{}\"", key)
            };
        }

        if (std::holds_alternative<TableIdx>(value)) {
            [[unlikely]]
            throw std::runtime_error{
                std::format("A subtable cannot be added under key \"{}\" as a value.", key)
            };
        }
        auto [where, inserted] = m_key_values.emplace(key, std::move(value));
        return where->second;
    }

    Table& Table::establish_subtable(std::string_view key, bool * const did_insertion) {
        // First, try to get as table:
        if (const auto subtable_iter = m_subtables.find(key); subtable_iter != m_subtables.end()) {
            if (did_insertion) {
                *did_insertion = false;
            }
            return *(subtable_iter->second);
        }

        // Next, try to get as the last element of an already established array:
        if (const auto array_iter = m_array_subtables.find(key); array_iter != m_array_subtables.end()) {
            if (array_iter->second.empty()) { [[unlikely]]
                throw std::runtime_error{
                    std::format("Key \"{}\" found, but it corresponds to an empty subtable array.", key)
                };
            }
            return array_iter->second.back();
        }

        // Ensure no value exists under this key
        if (auto kv_index = m_key_values.find(key); kv_index != m_key_values.end()) {
            throw std::runtime_error{
                std::format("Key \"{}\" found, but it is a value, not a subtable.", key)
            };
        }

        // Create new subtable with key
        auto [inserted_iter, was_new] = m_subtables.emplace(key, std::make_unique<Table>());
        if (did_insertion) {
            *did_insertion = was_new; // Possibly always true by construction
        }
        return *inserted_iter->second;
    }

    TableArray& Table::establish_subtable_array(std::string_view key) {
        // First, try to get existing table array :
        if (const auto existing_iter = m_array_subtables.find(key); existing_iter != m_array_subtables.end()) {
            return existing_iter->second;
        }

        // Otherwise, check for uniqueness so that we might insert
        if (!this->check_unique(key)) {
            throw std::runtime_error{
                std::format("Table already contains a key \"{}\"", key)
            };
        }

        auto [inserted_iter, was_new] = m_array_subtables.emplace(key, TableArray{});
        return inserted_iter->second;
    }

    [[noreturn]] void Table::throw_subtable_not_found(std::string_view key) const {
        if (const auto kv_index = m_key_values.find(key); kv_index != m_key_values.end()) {
            throw std::runtime_error{
                std::format("Key \"{}\" was found, but it is a value, not a subtable.", key)
            };
        } else if (const auto arr_index = m_array_subtables.find(key); arr_index != m_array_subtables.end()) {
            throw std::runtime_error{
                std::format("Key \"{}\" was found, but it is a subtable array, not a value.", key)
            };
        } else {
            throw std::runtime_error{
                std::format("Could not find subtable with key \"{}\"", key)
            };
        }
    }

    [[noreturn]] void Table::throw_subtable_array_not_found(std::string_view key) const {
        if (const auto subtable_iter = m_subtables.find(key); subtable_iter != m_subtables.end()) {
            throw std::runtime_error{
                std::format("Key \"{}\" found, but it is a subtable, not a subtable array.", key)
            };
        } else if (const auto kv_index = m_key_values.find(key); kv_index != m_key_values.end()) {
            throw std::runtime_error{
                std::format("Key \"{}\" found, but it is a value, not a subtable array.", key)
            };
        } else {
            throw std::runtime_error{
                std::format("Could not find subtable array with key \"{}\"", key)
            };
        }
    }

    [[noreturn]] void Table::throw_value_not_found(std::string_view key) const {
        if (const auto subtable_iter = m_subtables.find(key); subtable_iter != m_subtables.end()) {
            throw std::runtime_error{
                std::format("Key \"{}\" found, but it is a subtable, not a value.", key)
            };
        } else if (const auto arr_index = m_array_subtables.find(key); arr_index != m_array_subtables.end()) {
            throw std::runtime_error{
                std::format("Key \"{}\" found, but it is a subtable array, not a value.", key)
            };
        } else {
            throw std::runtime_error{
                std::format("Key \"{}\" was not found.", key)
            };
        }
    }
}