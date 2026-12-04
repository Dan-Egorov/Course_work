#pragma once
#include "VersionControl.h"
#include "hash_table.h"
#include <map>
#include <string>
#include <vector>
#include <utility>

class VersionControlHashTable {
private:
    struct Commit {
        HashTable frame;
        std::string parent;

        Commit(HashTable frame, std::string parent)
            : frame(std::move(frame)), parent(std::move(parent)) {}
    };

    std::map<std::string, Commit> commits;
    std::map<std::string, std::string> branches;

    std::string currentBranch;
    HashTable working;

    bool isAncestor(std::string ancestor, std::string descendant);

    void mergeSort(std::vector<std::pair<std::string, std::string>>& entries,
        std::vector<std::pair<std::string, std::string>>& temp,
        std::size_t left, std::size_t right);

    std::vector<std::pair<std::string, std::string>> getSortedEntries(HashTable& table);
    bool sameState(HashTable& first, HashTable& second);

public:
    VersionControlHashTable();

    bool commit(std::string cid);
    void put(std::string key, std::string value);
    std::string get(std::string key);

    bool read(std::string cid, std::string key, std::string& value);
    bool branch(std::string name);
    bool checkout(std::string name);
    bool del(std::string key);
    std::vector<DiffEntry> diff(std::string cid1, std::string cid2);
    MergeResult merge(std::string name);

    HashTable getWorking();
    bool has_commit(std::string cid);
};
