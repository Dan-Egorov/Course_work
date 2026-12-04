#include <gtest/gtest.h>
#include "../modules/hash_table.h"

/*
g++ -std=c++20 -Wall -Wextra -Wpedantic \
modules/hash_table.cpp \
tests/test_base_hash.cpp \
-I/opt/homebrew/include \
-L/opt/homebrew/lib \
-lgtest -lgtest_main -pthread \
-o test_base_hash
*/

TEST(HashTableTest, InitiallyEmpty) {
    HashTable table;

    EXPECT_TRUE(table.empty());
    EXPECT_EQ(table.size(), 0);
}

TEST(HashTableTest, InsertAndGet) {
    HashTable table;
    std::string value;

    table.put("apple", "red");

    EXPECT_TRUE(table.get("apple", value));
    EXPECT_EQ(value, "red");
    EXPECT_EQ(table.size(), 1);
}

TEST(HashTableTest, GetMissingKey) {
    HashTable table;
    std::string value;

    EXPECT_FALSE(table.get("missing", value));
}

TEST(HashTableTest, UpdateExistingKey) {
    HashTable table;
    std::string value;

    table.put("apple", "red");
    table.put("apple", "green");

    EXPECT_TRUE(table.get("apple", value));
    EXPECT_EQ(value, "green");
    EXPECT_EQ(table.size(), 1);
}

TEST(HashTableTest, DeleteExistingKey) {
    HashTable table;
    std::string value;

    table.put("apple", "red");

    EXPECT_TRUE(table.del("apple"));
    EXPECT_FALSE(table.get("apple", value));
    EXPECT_EQ(table.size(), 0);
    EXPECT_TRUE(table.empty());
}

TEST(HashTableTest, DeleteMissingKey) {
    HashTable table;

    EXPECT_FALSE(table.del("missing"));
    EXPECT_EQ(table.size(), 0);
}

TEST(HashTableTest, DeleteOneOfSeveralKeys) {
    HashTable table;
    std::string value;

    table.put("apple", "red");
    table.put("banana", "yellow");
    table.put("grape", "purple");

    EXPECT_TRUE(table.del("banana"));

    EXPECT_TRUE(table.get("apple", value));
    EXPECT_EQ(value, "red");

    EXPECT_FALSE(table.get("banana", value));

    EXPECT_TRUE(table.get("grape", value));
    EXPECT_EQ(value, "purple");

    EXPECT_EQ(table.size(), 2);
}

TEST(HashTableTest, RehashPreservesElements) {
    HashTable table;
    std::string value;

    for (int i = 0; i < 1000; i++) {
        table.put("key" + std::to_string(i),
                  "value" + std::to_string(i));
    }

    EXPECT_EQ(table.size(), 1000);

    for (int i = 0; i < 1000; i++) {
        std::string key = "key" + std::to_string(i);
        std::string expected = "value" + std::to_string(i);

        ASSERT_TRUE(table.get(key, value));
        EXPECT_EQ(value, expected);
    }
}

TEST(HashTableTest, MultipleUpdatesAndDeletes) {
    HashTable table;
    std::string value;

    table.put("a", "1");
    table.put("b", "2");
    table.put("c", "3");

    table.put("a", "10");
    table.put("b", "20");

    EXPECT_EQ(table.size(), 3);

    EXPECT_TRUE(table.del("c"));
    EXPECT_TRUE(table.del("a"));

    EXPECT_EQ(table.size(), 1);

    EXPECT_TRUE(table.get("b", value));
    EXPECT_EQ(value, "20");
}

TEST(HashTableTest, GetAllReturnsAllElements) {
    HashTable table;

    table.put("apple", "red");
    table.put("banana", "yellow");
    table.put("grape", "purple");

    auto entries = table.get_all();

    EXPECT_EQ(entries.size(), 3);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}