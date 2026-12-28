/**
 * @file table_array.cpp
 * @brief Implementation for parsed output TableArray type.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 28/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
 */


module tomatl;

import std;

namespace TOMatL {
    Table& TableArray::emplace_back() {
        auto ptr = std::make_unique<Table>();
        auto& table_obj = *ptr;
        m_subtables.emplace_back(std::move(ptr));
        return table_obj;
    }
}