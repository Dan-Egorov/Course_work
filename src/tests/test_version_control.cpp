#include <gtest/gtest.h>
#include "../modules/VersionControl.h"
#include <string>

/*
g++ -std=c++20 -Wall -Wextra -Wpedantic \
    modules/avl_tree.cpp modules/VersionControl.cpp \
    tests/test_version_control.cpp \
    -I/opt/homebrew/include \
    -L/opt/homebrew/lib \
    -lgtest -lgtest_main -pthread \
    -o test_version_control
 */

// Проверка начального состояния
TEST(VersionControl, InitialState) {
    VersionControl vc;

    EXPECT_EQ(vc.get("missing"), "NONE");
    EXPECT_TRUE(vc.has_commit("0"));

    std::string value;
    EXPECT_FALSE(vc.read("0", "missing", value));
}

// Проверка добавления и чтения пары
TEST(VersionControl, PutAndGet) {
    VersionControl vc;

    vc.put("apple", "red");
    EXPECT_EQ(vc.get("apple"), "red");

    vc.put("apple", "green");
    EXPECT_EQ(vc.get("apple"), "green");
}

// Проверка удаления
TEST(VersionControl, DeleteExistingKey) {
    VersionControl vc;

    vc.put("key", "value");

    EXPECT_TRUE(vc.del("key"));
    EXPECT_EQ(vc.get("key"), "NONE");
    EXPECT_FALSE(vc.del("key"));
}

// Проверка сохранения снимка при COMMIT
TEST(VersionControl, CommitPreservesSnapshot) {
    VersionControl vc;

    vc.put("key", "old");
    EXPECT_TRUE(vc.commit("A"));

    vc.put("key", "new");

    std::string value;
    EXPECT_TRUE(vc.read("A", "key", value));
    EXPECT_EQ(value, "old");

    EXPECT_EQ(vc.get("key"), "new");
}

// Проверка повторного использования ID коммита
TEST(VersionControl, DuplicateCommitId) {
    VersionControl vc;

    EXPECT_TRUE(vc.commit("A"));
    EXPECT_FALSE(vc.commit("A"));
    EXPECT_TRUE(vc.has_commit("A"));
}

// Проверка создания веток и переключения между ними
TEST(VersionControl, BranchAndCheckout) {
    VersionControl vc;

    vc.put("first", "1");
    EXPECT_TRUE(vc.commit("A"));

    EXPECT_TRUE(vc.branch("feature"));
    EXPECT_FALSE(vc.branch("feature"));
    EXPECT_FALSE(vc.branch("main"));

    vc.put("second", "2");
    EXPECT_TRUE(vc.commit("B"));

    EXPECT_TRUE(vc.checkout("feature"));
    EXPECT_EQ(vc.get("first"), "1");
    EXPECT_EQ(vc.get("second"), "NONE");

    EXPECT_TRUE(vc.checkout("main"));
    EXPECT_EQ(vc.get("first"), "1");
    EXPECT_EQ(vc.get("second"), "2");
}

// Проверка переключения на несуществующую ветку
TEST(VersionControl, CheckoutMissingBranch) {
    VersionControl vc;
    EXPECT_FALSE(vc.checkout("missing"));
    EXPECT_EQ(vc.get("anything"), "NONE");
}

// Проверка потери несохранённых изменений при CHECKOUT
TEST(VersionControl, CheckoutDiscardsWorkingChanges) {
    VersionControl vc;

    vc.put("key", "saved");
    EXPECT_TRUE(vc.commit("A"));

    vc.put("key", "unsaved");
    EXPECT_EQ(vc.get("key"), "unsaved");

    EXPECT_TRUE(vc.checkout("main"));
    EXPECT_EQ(vc.get("key"), "saved");
}

// Проверка чтения несуществующего коммита
TEST(VersionControl, ReadMissingCommit) {
    VersionControl vc;
    std::string value;
    EXPECT_FALSE(vc.read("missing", "key", value));
}

// Проверка DIFF между двумя коммитами
TEST(VersionControl, DiffBetweenCommits) {
    VersionControl vc;

    vc.put("a", "1");
    vc.put("b", "2");
    EXPECT_TRUE(vc.commit("A"));

    vc.put("a", "10");
    vc.del("b");
    vc.put("c", "3");
    EXPECT_TRUE(vc.commit("B"));

    auto changes = vc.diff("A", "B");
    EXPECT_EQ(changes.size(), 3);

    auto reverseChanges = vc.diff("B", "A");
    EXPECT_EQ(reverseChanges.size(), 3);
}

// Проверка DIFF одинаковых коммитов
TEST(VersionControl, DiffSameCommit) {
    VersionControl vc;

    vc.put("key", "value");
    EXPECT_TRUE(vc.commit("A"));

    auto changes = vc.diff("A", "A");
    EXPECT_TRUE(changes.empty());
}

// Проверка DIFF с несуществующим коммитом
TEST(VersionControl, DiffMissingCommit) {
    VersionControl vc;

    EXPECT_TRUE(vc.diff("0", "missing").empty());
    EXPECT_TRUE(vc.diff("missing", "0").empty());
}

// Проверка успешного fast-forward MERGE
TEST(VersionControl, MergeFastForward) {
    VersionControl vc;

    EXPECT_TRUE(vc.branch("feature"));

    EXPECT_TRUE(vc.checkout("feature"));
    vc.put("key", "value");
    EXPECT_TRUE(vc.commit("A"));

    EXPECT_TRUE(vc.checkout("main"));

    EXPECT_EQ(vc.merge("feature"), MergeResult::SUCCESS);
    EXPECT_EQ(vc.get("key"), "value");
}

// Проверка MERGE, когда целевая ветка уже является предком текущей
TEST(VersionControl, MergeAncestorDoesNotChangeState) {
    VersionControl vc;

    vc.put("first", "1");
    EXPECT_TRUE(vc.commit("A"));

    EXPECT_TRUE(vc.branch("old"));

    vc.put("second", "2");
    EXPECT_TRUE(vc.commit("B"));

    EXPECT_EQ(vc.merge("old"), MergeResult::SUCCESS);

    EXPECT_EQ(vc.get("first"), "1");
    EXPECT_EQ(vc.get("second"), "2");
}

// Проверка MERGE при несохранённых изменениях
TEST(VersionControl, MergeWithDirtyWorkingState) {
    VersionControl vc;

    EXPECT_TRUE(vc.branch("feature"));

    vc.put("key", "saved");
    EXPECT_TRUE(vc.commit("A"));

    vc.put("key", "unsaved");

    EXPECT_EQ(vc.merge("feature"), MergeResult::STATE);
    EXPECT_EQ(vc.get("key"), "unsaved");
}

// Проверка MERGE расходящихся веток
TEST(VersionControl, MergeDivergedBranches) {
    VersionControl vc;

    vc.put("base", "value");
    EXPECT_TRUE(vc.commit("A"));

    EXPECT_TRUE(vc.branch("feature"));

    vc.put("main_key", "main");
    EXPECT_TRUE(vc.commit("B"));

    EXPECT_TRUE(vc.checkout("feature"));

    vc.put("feature_key", "feature");
    EXPECT_TRUE(vc.commit("C"));

    EXPECT_TRUE(vc.checkout("main"));

    EXPECT_EQ(vc.merge("feature"), MergeResult::STATE);
}

// Проверка MERGE с несуществующей веткой
TEST(VersionControl, MergeMissingBranch) {
    VersionControl vc;

    EXPECT_EQ(vc.merge("missing"), MergeResult::NOT_FOUND);
}

// Проверка независимости рабочего состояния после COMMIT
TEST(VersionControl, WorkingStateIsIndependentFromCommit) {
    VersionControl vc;

    vc.put("a", "1");
    EXPECT_TRUE(vc.commit("A"));

    vc.del("a");
    vc.put("b", "2");

    std::string value;

    EXPECT_TRUE(vc.read("A", "a", value));
    EXPECT_EQ(value, "1");

    EXPECT_FALSE(vc.read("A", "b", value));

    EXPECT_EQ(vc.get("a"), "NONE");
    EXPECT_EQ(vc.get("b"), "2");
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}