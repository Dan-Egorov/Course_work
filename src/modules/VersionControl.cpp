#include "VersionControl.h"

VersionControl::VersionControl() {
    commits.emplace("0", Commit(PersistentAVLTree(), ""));
    branches.emplace("main", "0");
    currentBranch = "main";
    working = PersistentAVLTree();
}

bool VersionControl::commit(std::string cid) {
    if (commits.find(cid) != commits.end()) return false;

    std::string parent = branches.at(currentBranch);
    commits.emplace(cid, Commit(working, parent));
    branches.at(currentBranch) = cid;

    return true;
}

void VersionControl::put(std::string key, std::string value) {
    working = working.put(key, value);
}

std::string VersionControl::get(std::string key) {
    std::string value;

    if (!working.get(key, value)) return "NONE";

    return value;
}

bool VersionControl::read(std::string cid, std::string key, std::string& value) {
    std::map<std::string, Commit>::iterator it = commits.find(cid);

    if (it == commits.end()) return false;

    return it->second.frame.get(key, value);
}

bool VersionControl::branch(std::string name) {
    if (branches.find(name) != branches.end()) return false;

    branches.emplace(name, branches.at(currentBranch));

    return true;
}

bool VersionControl::checkout(std::string name) {
    std::map<std::string, std::string>::iterator it = branches.find(name);

    if (it == branches.end()) return false;

    currentBranch = name;
    working = commits.at(it->second).frame;

    return true;
}

bool VersionControl::del(std::string key) {
    std::string value;

    if (!working.get(key, value)) return false;

    working = working.del(key);

    return true;
}

std::vector<DiffEntry> VersionControl::diff(std::string cid1, std::string cid2) {
    std::map<std::string, Commit>::iterator it1 = commits.find(cid1);
    std::map<std::string, Commit>::iterator it2 = commits.find(cid2);

    if (it1 == commits.end() || it2 == commits.end()) return {};

    return it1->second.frame.diff(it2->second.frame);
}

bool VersionControl::isAncestor(std::string ancestor, std::string descendant) {
    std::string current = descendant;

    while (current != "") {
        if (current == ancestor) return true;
        current = commits.at(current).parent;
    }

    return false;
}

MergeResult VersionControl::merge(std::string name) {
    std::map<std::string, std::string>::iterator it = branches.find(name);

    if (it == branches.end()) return MergeResult::NOT_FOUND;

    std::string currentHead = branches.at(currentBranch);
    std::string targetHead = it->second;
    PersistentAVLTree currentFrame = commits.at(currentHead).frame;

    if (!working.diff(currentFrame).empty()) return MergeResult::STATE;

    if (isAncestor(currentHead, targetHead)) {
        branches.at(currentBranch) = targetHead;
        working = commits.at(targetHead).frame;
        return MergeResult::SUCCESS;
    }

    if (isAncestor(targetHead, currentHead)) return MergeResult::SUCCESS;

    return MergeResult::STATE;
}

PersistentAVLTree VersionControl::getWorking() {
    return working;
}

bool VersionControl::has_commit(std::string cid) {
    return commits.find(cid) != commits.end();
}