#include "VersionControlHashTab.h"
#include <utility>

VersionControlHashTable::VersionControlHashTable() {
    commits.emplace("0", Commit(HashTable(), ""));
    branches.emplace("main", "0");
    currentBranch = "main";
    working = HashTable();
}

bool VersionControlHashTable::commit(std::string cid) {
    if (commits.find(cid) != commits.end()) {
        return false;
    }
    std::string parent = branches.at(currentBranch);

    commits.emplace(cid, Commit(working, parent));
    branches.at(currentBranch) = cid;
    return true;
}

void VersionControlHashTable::put(std::string key, std::string value) {
    working.put(std::move(key), std::move(value));
}

std::string VersionControlHashTable::get(std::string key) {
    std::string value;
    if (!working.get(key, value)) {
        return "NONE";
    }
    return value;
}

bool VersionControlHashTable::read(std::string cid, std::string key, std::string& value) {
    std::map<std::string, Commit>::iterator it = commits.find(cid);
    if (it == commits.end()) {
        return false;
    }
    return it->second.frame.get(key, value);
}

bool VersionControlHashTable::branch(std::string name) {
    if (branches.find(name) != branches.end()) {
        return false;
    }

    branches.emplace(name, branches.at(currentBranch));
    return true;
}

bool VersionControlHashTable::checkout(std::string name) {
    std::map<std::string, std::string>::iterator it = branches.find(name);
    if (it == branches.end()) {
        return false;
    }
    currentBranch = name;
    working = commits.at(it->second).frame;
    return true;
}

bool VersionControlHashTable::del(std::string key) {
    return working.del(key);
}

void VersionControlHashTable::mergeSort(std::vector<std::pair<std::string, std::string>>& entries,
    std::vector<std::pair<std::string, std::string>>& temp,
    std::size_t left, std::size_t right) {
    if (right - left <= 1) {
        return;
    }

    std::size_t middle = left + (right - left) / 2;

    mergeSort(entries, temp, left, middle);
    mergeSort(entries, temp, middle, right);

    std::size_t i = left;
    std::size_t j = middle;
    std::size_t k = left;

    while (i < middle && j < right) {
        if (entries[i].first <= entries[j].first) {
            temp[k++] = entries[i++];
        } else {
            temp[k++] = entries[j++];
        }
    }

    while (i < middle) {
        temp[k++] = entries[i++];
    }

    while (j < right) {
        temp[k++] = entries[j++];
    }

    for (std::size_t p = left; p < right; p++) {
        entries[p] = temp[p];
    }
}

std::vector<std::pair<std::string, std::string>>
VersionControlHashTable::getSortedEntries(HashTable& table) {
    std::vector<std::pair<std::string, std::string>> entries = table.get_all();
    std::vector<std::pair<std::string, std::string>> temp(entries.size());

    mergeSort(entries, temp, 0, entries.size());
    return entries;
}

bool VersionControlHashTable::sameState(HashTable& first, HashTable& second) {
    std::vector<std::pair<std::string, std::string>> a = getSortedEntries(first);
    std::vector<std::pair<std::string, std::string>> b = getSortedEntries(second);

    if (a.size() != b.size()) {
        return false;
    }

    for (std::size_t i = 0; i < a.size(); i++) {
        if (a[i] != b[i]) {
            return false;
        }
    }
    return true;
}

std::vector<DiffEntry> VersionControlHashTable::diff(std::string cid1, std::string cid2) {
    std::map<std::string, Commit>::iterator it1 = commits.find(cid1);
    std::map<std::string, Commit>::iterator it2 = commits.find(cid2);

    if (it1 == commits.end() || it2 == commits.end()) {
        return {};
    }

    std::vector<std::pair<std::string, std::string>> a = getSortedEntries(it1->second.frame);
    std::vector<std::pair<std::string, std::string>> b = getSortedEntries(it2->second.frame);

    std::vector<DiffEntry> result;

    std::size_t i = 0;
    std::size_t j = 0;

    while (i < a.size() && j < b.size()) {
        if (a[i].first < b[j].first) {
            result.push_back({"DEL", a[i].first, a[i].second, ""});
            i++;
        } else if (a[i].first > b[j].first) {
            result.push_back({"ADD", b[j].first, "", b[j].second});
            j++;
        } else {
            if (a[i].second != b[j].second) {
                result.push_back({"MOD", a[i].first, a[i].second, b[j].second});
            }

            i++;
            j++;
        }
    }

    while (i < a.size()) {
        result.push_back({"DEL", a[i].first, a[i].second, ""});
        i++;
    }

    while (j < b.size()) {
        result.push_back({"ADD", b[j].first, "", b[j].second});
        j++;
    }

    return result;
}

bool VersionControlHashTable::isAncestor(std::string ancestor, std::string descendant) {
    std::string current = descendant;

    while (current != "") {
        if (current == ancestor) {
            return true;
        }

        current = commits.at(current).parent;
    }

    return false;
}

MergeResult VersionControlHashTable::merge(std::string name) {
    std::map<std::string, std::string>::iterator it = branches.find(name);
    if (it == branches.end()) {
        return MergeResult::NOT_FOUND;
    }

    std::string currentHead = branches.at(currentBranch);
    std::string targetHead = it->second;

    HashTable& currentFrame = commits.at(currentHead).frame;

    if (!sameState(working, currentFrame)) {
        return MergeResult::STATE;
    }

    if (isAncestor(currentHead, targetHead)) {
        branches.at(currentBranch) = targetHead;
        working = commits.at(targetHead).frame;

        return MergeResult::SUCCESS;
    }

    if (isAncestor(targetHead, currentHead)) {
        return MergeResult::SUCCESS;
    }

    return MergeResult::STATE;
}

HashTable VersionControlHashTable::getWorking() {
    return working;
}

bool VersionControlHashTable::has_commit(std::string cid) {
    return commits.find(cid) != commits.end();
}
