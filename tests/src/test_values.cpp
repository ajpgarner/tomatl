/**
 * @file test_values.cpp
 * @brief Unit tests for TOML parsed value classes.
 * @author Andrew J. P. Garner (https://github.com/ajpgarner)
 * @date 26/12/2026
 * @copyright Copyright (c) 2026 Andrew J. P. Garner
*/

#include <gtest/gtest.h>

import std;
import tomatl;

namespace TOMatL::Tests {

    TEST(Values, AnyVector) {
        AnyVector v;
        v.push_back(std::string("hello"));
        v.push_back(true);
        v.push_back(1234);
        v.push_back(1.5555e3);

        AnyVector v_sub;
        v_sub.push_back(std::string("world"));
        v_sub.push_back(3);
        v.push_back(std::move(v_sub));

        auto inline_table = std::make_unique<Table>();
        inline_table->add_value("x", "something");
        v.push_back(std::move(inline_table));

        EXPECT_EQ(v.at<std::string>(0), "hello");
        EXPECT_EQ(v.at<bool>(1), true);
        EXPECT_EQ(v.at<int64_t>(2), 1234);
        EXPECT_EQ(v.at<double>(3), 1.5555e3);
        auto& v2 = v.at<AnyVector>(4);
        EXPECT_EQ(v2.at<std::string>(0), "world");
        EXPECT_EQ(v2.at<int64_t>(1), 3);

        auto& vtable = v.at<Table>(5);
        EXPECT_EQ(vtable.get<std::string>("x"), "something");
    }

    TEST(Values, SubtableArray) {
        TableArray table_array;
        EXPECT_TRUE(table_array.empty());
        EXPECT_EQ(table_array.size(), 0);
        auto& table = table_array.emplace_back();
        ASSERT_FALSE(table_array.empty());
        ASSERT_EQ(table_array.size(), 1);
        auto& table_indexed = table_array[0];
        EXPECT_EQ(&table, &table_indexed);
    }

    TEST(Values, AddAndRetrieveValues) {
        Table table;
        EXPECT_TRUE(table.empty());
        table.add_value("hello", std::string("world"));
        table.add_value("polymorph", 1337);
        EXPECT_FALSE(table.empty());

        EXPECT_EQ(table.value_entry_count(), 2);
        EXPECT_EQ(table.subtable_count(), 0);

        EXPECT_THROW(table.add_value("hello", std::string("already here")), std::runtime_error);
        EXPECT_THROW(table.establish_subtable("hello"), std::runtime_error);
        EXPECT_THROW(table.establish_subtable_array("hello"), std::runtime_error);

        EXPECT_EQ(table.get<std::string>("hello"), "world");
        EXPECT_EQ(table.get<int64_t>("polymorph"), 1337);

        EXPECT_THROW(table.get<std::string>("missing"), std::runtime_error);
        EXPECT_THROW(table.get<std::string>("polymorph"), std::runtime_error);


        const auto& c_table = table;
        EXPECT_EQ(c_table.get<std::string>("hello"), "world");
    }

    TEST(Values, CloseTable) {
        Table table;
        EXPECT_FALSE(table.closed());
        table.add_value("hello", std::string("world"));
        table.close();
        EXPECT_TRUE(table.closed());
        EXPECT_THROW(table.add_value("cheese", std::string("cake")), std::runtime_error);
    }

    TEST(Values, AddAndRetrieveSubtables) {
        Table table;
        bool did_insertion_once;
        auto& insertion_ref = table.establish_subtable("cakes", &did_insertion_once);

        EXPECT_TRUE(did_insertion_once);
        EXPECT_EQ(table.value_entry_count(), 0);
        EXPECT_EQ(table.subtable_count(), 1);
        EXPECT_EQ(table.subtable_array_count(), 0);

        auto& subtable = table.get<Table>("cakes");
        ASSERT_EQ(&insertion_ref, &subtable);
        EXPECT_EQ(subtable.value_entry_count(), 0);
        EXPECT_EQ(subtable.subtable_count(), 0);
        EXPECT_EQ(subtable.subtable_array_count(), 0);

        // Double establishment does not insert again:
        bool did_insertion_twice;
        auto& table_alias = table.establish_subtable("cakes", &did_insertion_twice);
        EXPECT_FALSE(did_insertion_twice);
        EXPECT_EQ(&insertion_ref, &table_alias);

        const auto& c_table = table;
        const auto& c_subtable = c_table.get<Table>("cakes");

        EXPECT_THROW(table.establish_subtable_array("cakes"), std::runtime_error);
        EXPECT_THROW(table.add_value("cakes", std::string("cheesecake")), std::runtime_error);
    }

    TEST(Values, AddAndRetrieveSubtableArrays) {
        Table table;

        auto& st_array = table.establish_subtable_array("something");

        EXPECT_THROW(table.establish_subtable("something"), std::runtime_error);
        EXPECT_THROW(table.add_value("something", 1053), std::runtime_error);
    }

    TEST(Values, EstablishIntoArray) {
        Table table;
        auto& array_front = table.add_subtable_in_array("hello");
        auto& alias = table.establish_subtable("hello");
        EXPECT_EQ(&array_front, &alias);
    }

    TEST(Values, GetOrAddRecursive) {
        std::array<const std::string_view, 3> key_list = {"top", "middle", "bottom"};

        Table table;
        bool did_insertion_first;
        auto& result = table.establish_subtable_recursive(key_list.begin(), key_list.end(), &did_insertion_first);
        EXPECT_TRUE(did_insertion_first);

        auto& direct = table.get<Table>("top").get<Table>("middle").get<Table>("bottom");
        EXPECT_EQ(&result, &direct);

        auto& alternative = table.get_subtable_recursive(key_list.begin(), key_list.end());

        EXPECT_EQ(&result, &alternative);

        const Table& c_table = table;

        const auto& c_alternative = c_table.get_subtable_recursive(key_list.begin(), key_list.end());
        EXPECT_EQ(&result, &c_alternative);

        // Add another branch
        std::array<const std::string_view, 3> alt_key_list = {"top", "middle", "alternative"};
        bool did_insertion_second;
        auto& alt_branch =  table.establish_subtable_recursive(alt_key_list.begin(), alt_key_list.end(), &did_insertion_second);
        EXPECT_NE(&result, &alt_branch);
        EXPECT_TRUE(did_insertion_second); // alternative is new table

        auto& middle = table.get<Table>("top").get<Table>("middle");
        EXPECT_EQ(middle.subtable_count(), 2);

        // Re-establish first branch
        bool did_insertion_alias;
        auto& result_alias = table.establish_subtable_recursive(key_list.begin(), key_list.end(), &did_insertion_alias);
        EXPECT_FALSE(did_insertion_alias);
        EXPECT_EQ(&result, &result_alias);
    }
}
