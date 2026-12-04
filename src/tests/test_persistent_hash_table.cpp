#include <gtest/gtest.h>
#include "../modules/persistent_hash_table.h"
#include <string>
#include <vector>

/*
g++ -std=c++20 -Wall -Wextra -Wpedantic \
modules/persistent_hash_table.cpp \
tests/test_persistent_hash_table.cpp \
-I/opt/homebrew/include \
-L/opt/homebrew/lib \
-lgtest -lgtest_main -pthread \
-o test_hash

./test_hash
*/

// Начальное состояние
TEST(PersistentHashTable, InitialState) {
    PersistentHashTable table;

    EXPECT_TRUE(table.empty());
    EXPECT_EQ(table.size(), 0);

    std::string value;
    EXPECT_FALSE(table.get("missing", value));
}

// Добавление и чтение
TEST(PersistentHashTable, PutAndGet) {
    PersistentHashTable table;

    table = table.put("apple", "red");
    table = table.put("banana", "yellow");

    std::string value;

    EXPECT_TRUE(table.get("apple", value));
    EXPECT_EQ(value, "red");

    EXPECT_TRUE(table.get("banana", value));
    EXPECT_EQ(value, "yellow");

    EXPECT_FALSE(table.get("orange", value));
}

// Перезапись существующего ключа
TEST(PersistentHashTable, UpdateExistingKey) {
    PersistentHashTable table;

    table = table.put("key", "old");
    table = table.put("key", "new");

    std::string value;

    EXPECT_TRUE(table.get("key", value));
    EXPECT_EQ(value, "new");

    EXPECT_EQ(table.size(), 1);
}

// Удаление существующего ключа
TEST(PersistentHashTable, DeleteExistingKey) {
    PersistentHashTable table;

    table = table.put("a", "1");
    table = table.put("b", "2");

    table = table.del("a");

    std::string value;

    EXPECT_FALSE(table.get("a", value));
    EXPECT_TRUE(table.get("b", value));
    EXPECT_EQ(value, "2");

    EXPECT_EQ(table.size(), 1);
}

// Удаление отсутствующего ключа
TEST(PersistentHashTable, DeleteMissingKey) {
    PersistentHashTable table;

    table = table.put("a", "1");

    PersistentHashTable result = table.del("missing");

    EXPECT_EQ(result.size(), 1);

    std::string value;
    EXPECT_TRUE(result.get("a", value));
    EXPECT_EQ(value, "1");
}

// Удаление всех элементов
TEST(PersistentHashTable, DeleteAllElements) {
    PersistentHashTable table;

    table = table.put("a", "1");
    table = table.put("b", "2");

    table = table.del("a");
    table = table.del("b");

    EXPECT_TRUE(table.empty());
    EXPECT_EQ(table.size(), 0);
}

// Сохранение старой версии после PUT
TEST(PersistentHashTable, PersistenceAfterPut) {
    PersistentHashTable first;

    first = first.put("a", "1");

    PersistentHashTable second = first.put("b", "2");

    std::string value;

    EXPECT_TRUE(first.get("a", value));
    EXPECT_EQ(value, "1");

    EXPECT_FALSE(first.get("b", value));

    EXPECT_TRUE(second.get("a", value));
    EXPECT_EQ(value, "1");

    EXPECT_TRUE(second.get("b", value));
    EXPECT_EQ(value, "2");
}

// Сохранение старой версии после DEL
TEST(PersistentHashTable, PersistenceAfterDelete) {
    PersistentHashTable first;

    first = first.put("a", "1");
    first = first.put("b", "2");

    PersistentHashTable second = first.del("a");

    std::string value;

    EXPECT_TRUE(first.get("a", value));
    EXPECT_EQ(value, "1");

    EXPECT_FALSE(second.get("a", value));

    EXPECT_TRUE(second.get("b", value));
    EXPECT_EQ(value, "2");
}

// Независимость нескольких версий
TEST(PersistentHashTable, MultipleVersions) {
    PersistentHashTable v0;

    PersistentHashTable v1 = v0.put("a", "1");
    PersistentHashTable v2 = v1.put("b", "2");
    PersistentHashTable v3 = v2.put("a", "3");
    PersistentHashTable v4 = v3.del("b");

    std::string value;

    EXPECT_TRUE(v0.empty());

    EXPECT_EQ(v1.size(), 1);
    EXPECT_EQ(v2.size(), 2);
    EXPECT_EQ(v3.size(), 2);
    EXPECT_EQ(v4.size(), 1);

    EXPECT_TRUE(v1.get("a", value));
    EXPECT_EQ(value, "1");

    EXPECT_TRUE(v2.get("a", value));
    EXPECT_EQ(value, "1");

    EXPECT_TRUE(v3.get("a", value));
    EXPECT_EQ(value, "3");

    EXPECT_FALSE(v4.get("b", value));
}

// Большое количество элементов
TEST(PersistentHashTable, ManyElements) {
    PersistentHashTable table;

    int n = 10000;

    for (int i = 0; i < n; ++i) {
        table = table.put(
            "key_" + std::to_string(i),
            "value_" + std::to_string(i)
        );
    }

    EXPECT_EQ(table.size(), n);

    for (int i = 0; i < n; ++i) {
        std::string value;

        EXPECT_TRUE(table.get("key_" + std::to_string(i), value));
        EXPECT_EQ(value, "value_" + std::to_string(i));
    }
}

// Повторная перезапись одного ключа
TEST(PersistentHashTable, RepeatedUpdate) {
    PersistentHashTable table;

    for (int i = 0; i < 100; ++i) {
        table = table.put("key", std::to_string(i));
    }

    std::string value;

    EXPECT_TRUE(table.get("key", value));
    EXPECT_EQ(value, "99");
    EXPECT_EQ(table.size(), 1);
}

// Проверка get_all
TEST(PersistentHashTable, GetAll) {
    PersistentHashTable table;

    table = table.put("a", "1");
    table = table.put("b", "2");
    table = table.put("c", "3");

    auto entries = table.get_all();

    EXPECT_EQ(entries.size(), 3);

    for (const auto& entry : entries) {
        std::string value;

        EXPECT_TRUE(table.get(entry.first, value));
        EXPECT_EQ(value, entry.second);
    }
}

// Работа с пустыми строками
TEST(PersistentHashTable, EmptyStrings) {
    PersistentHashTable table;

    table = table.put("", "");

    std::string value;

    EXPECT_TRUE(table.get("", value));
    EXPECT_EQ(value, "");
    EXPECT_EQ(table.size(), 1);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}