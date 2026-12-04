#pragma once
#include "avl_tree.h"
#include <string>
#include <map>
#include <vector>

enum class MergeResult {
    SUCCESS,
    NOT_FOUND,
    STATE
};

struct Commit {
    PersistentAVLTree frame;
    std::string parent;

    Commit(PersistentAVLTree frame, std::string parent) : frame(frame), parent(parent) {}
};

class VersionControl {
private:
    std::map<std::string, Commit> commits;
    std::map<std::string, std::string> branches;
    std::string currentBranch;
    PersistentAVLTree working;

    bool isAncestor(std::string ancestor, std::string descendant);

public:
    VersionControl();

    PersistentAVLTree getWorking();
    bool commit(std::string cid);
    void put(std::string key, std::string value);
    std::string get(std::string key);
    bool read(std::string cid, std::string key, std::string& value);
    bool branch(std::string name);
    bool checkout(std::string name);
    bool del(std::string key);
    std::vector<DiffEntry> diff(std::string cid1, std::string cid2);
    MergeResult merge(std::string name);
    bool has_commit(std::string cid);
};