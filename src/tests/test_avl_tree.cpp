#include <gtest/gtest.h>
#include "../modules/avl_tree.h"
#include <string>

/*
g++ -std=c++20 -Wall -Wextra -Wpedantic \
modules/avl_tree.cpp modules/VersionControl.cpp \
tests/test_avl_tree.cpp \
-I/opt/homebrew/include \
-L/opt/homebrew/lib \
-lgtest -lgtest_main -pthread \
-o test_avl_tree
*/

TEST(AVLTree, EmptyTree) {
    PersistentAVLTree tree;
    std::string value;

    EXPECT_FALSE(tree.get("key", value));
}

TEST(AVLTree, InsertAndGet) {
    PersistentAVLTree tree;

    tree = tree.put("apple", "red");
    tree = tree.put("banana", "yellow");
    tree = tree.put("cherry", "dark red");

    std::string value;

    ASSERT_TRUE(tree.get("apple", value));
    EXPECT_EQ(value, "red");

    ASSERT_TRUE(tree.get("banana", value));
    EXPECT_EQ(value, "yellow");

    ASSERT_TRUE(tree.get("cherry", value));
    EXPECT_EQ(value, "dark red");

    EXPECT_FALSE(tree.get("orange", value));
}

TEST(AVLTree, OverwriteValue) {
    PersistentAVLTree tree;

    tree = tree.put("key", "first");
    tree = tree.put("key", "second");

    std::string value;

    ASSERT_TRUE(tree.get("key", value));
    EXPECT_EQ(value, "second");
}

TEST(AVLTree, PersistentVersions) {
    PersistentAVLTree empty;

    PersistentAVLTree first = empty.put("a", "1");
    PersistentAVLTree second = first.put("b", "2");
    PersistentAVLTree third = second.put("a", "3");

    std::string value;

    EXPECT_FALSE(empty.get("a", value));

    ASSERT_TRUE(first.get("a", value));
    EXPECT_EQ(value, "1");
    EXPECT_FALSE(first.get("b", value));

    ASSERT_TRUE(second.get("a", value));
    EXPECT_EQ(value, "1");

    ASSERT_TRUE(second.get("b", value));
    EXPECT_EQ(value, "2");

    ASSERT_TRUE(third.get("a", value));
    EXPECT_EQ(value, "3");

    ASSERT_TRUE(third.get("b", value));
    EXPECT_EQ(value, "2");
}

TEST(AVLTree, DeleteExistingKey) {
    PersistentAVLTree tree;

    tree = tree.put("a", "1");
    tree = tree.put("b", "2");
    tree = tree.put("c", "3");

    tree = tree.del("b");

    std::string value;

    EXPECT_FALSE(tree.get("b", value));

    ASSERT_TRUE(tree.get("a", value));
    EXPECT_EQ(value, "1");

    ASSERT_TRUE(tree.get("c", value));
    EXPECT_EQ(value, "3");
}

TEST(AVLTree, DeleteDoesNotChangePreviousVersion) {
    PersistentAVLTree original;

    original = original.put("a", "1");
    original = original.put("b", "2");

    PersistentAVLTree modified = original.del("a");

    std::string value;

    EXPECT_FALSE(modified.get("a", value));

    ASSERT_TRUE(original.get("a", value));
    EXPECT_EQ(value, "1");

    ASSERT_TRUE(original.get("b", value));
    EXPECT_EQ(value, "2");
}

TEST(AVLTree, DeleteMissingKey) {
    PersistentAVLTree tree;

    tree = tree.put("a", "1");

    PersistentAVLTree modified = tree.del("missing");

    std::string value;

    ASSERT_TRUE(modified.get("a", value));
    EXPECT_EQ(value, "1");
}

TEST(AVLTree, DeleteRoot) {
    PersistentAVLTree tree;

    tree = tree.put("b", "2");
    tree = tree.put("a", "1");
    tree = tree.put("c", "3");

    tree = tree.del("b");

    std::string value;

    EXPECT_FALSE(tree.get("b", value));

    ASSERT_TRUE(tree.get("a", value));
    EXPECT_EQ(value, "1");

    ASSERT_TRUE(tree.get("c", value));
    EXPECT_EQ(value, "3");
}

TEST(AVLTree, InsertAscendingKeys) {
    PersistentAVLTree tree;

    for (int i = 0; i < 1000; ++i) {
        std::string key = "key" + std::to_string(i);
        std::string value = "value" + std::to_string(i);

        tree = tree.put(key, value);
    }

    for (int i = 0; i < 1000; ++i) {
        std::string key = "key" + std::to_string(i);
        std::string expected = "value" + std::to_string(i);
        std::string actual;

        ASSERT_TRUE(tree.get(key, actual));
        EXPECT_EQ(actual, expected);
    }
}

TEST(AVLTree, InsertDescendingKeys) {
    PersistentAVLTree tree;

    for (int i = 999; i >= 0; --i) {
        std::string key = "key" + std::to_string(i);
        std::string value = "value" + std::to_string(i);

        tree = tree.put(key, value);
    }

    for (int i = 0; i < 1000; ++i) {
        std::string key = "key" + std::to_string(i);
        std::string expected = "value" + std::to_string(i);
        std::string actual;

        ASSERT_TRUE(tree.get(key, actual));
        EXPECT_EQ(actual, expected);
    }
}

TEST(AVLTree, InsertAndDeleteManyKeys) {
    PersistentAVLTree tree;

    for (int i = 0; i < 500; ++i) {
        tree = tree.put(std::to_string(i), std::to_string(i * 10));
    }

    for (int i = 0; i < 500; i += 2) {
        tree = tree.del(std::to_string(i));
    }

    std::string value;

    for (int i = 0; i < 500; ++i) {
        bool exists = tree.get(std::to_string(i), value);

        if (i % 2 == 0) {
            EXPECT_FALSE(exists);
        } else {
            ASSERT_TRUE(exists);
            EXPECT_EQ(value, std::to_string(i * 10));
        }
    }
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}