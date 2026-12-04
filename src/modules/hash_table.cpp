#include "hash_table.h"
#include <functional>
#include <utility>

HashTable::HashTable(): buckets(16), count(0) {}

std::size_t HashTable::hashKey(std::string key) {
    return std::hash<std::string>{}(key) % buckets.size();
}

void HashTable::put(std::string key, std::string value) {
    std::size_t index = hashKey(key);

    for (std::pair<std::string, std::string>& entry : buckets[index]) {
        if (entry.first == key) {
            entry.second = value;
            return;
        }
    }

    buckets[index].emplace_back(std::move(key), std::move(value));
    count++;

    if (count * 4 > buckets.size() * 3) {
        rehash();
    }
}

bool HashTable::get(std::string key, std::string& value) {
    std::size_t index = hashKey(key);

    for (std::pair<std::string, std::string>& entry : buckets[index]) {
        if (entry.first == key) {
            value = entry.second;
            return true;
        }
    }

    return false;
}

bool HashTable::del(std::string key) {
    std::size_t index = hashKey(key);
    std::vector<std::pair<std::string, std::string>>& bucket = buckets[index];

    for (std::size_t i = 0; i < bucket.size(); i++) {
        if (bucket[i].first == key) {
            bucket.erase(bucket.begin() + i);
            count--;
            return true;
        }
    }

    return false;
}

void HashTable::rehash() {
    std::vector<std::vector<std::pair<std::string, std::string>>> old_buckets = std::move(buckets);

    buckets.clear();
    buckets.resize(old_buckets.size() * 2);

    for (std::vector<std::pair<std::string, std::string>>& bucket : old_buckets) {
        for (std::pair<std::string, std::string>& entry : bucket) {
            std::size_t index = hashKey(entry.first);
            buckets[index].push_back(std::move(entry));
        }
    }
}

std::size_t HashTable::size() {
    return count;
}

bool HashTable::empty() {
    return count == 0;
}

std::vector<std::pair<std::string, std::string>> HashTable::get_all() {
    std::vector<std::pair<std::string, std::string>> result;
    result.reserve(count);

    for (std::vector<std::pair<std::string, std::string>>& bucket : buckets) {
        for (std::pair<std::string, std::string>& entry : bucket) {
            result.push_back(entry);
        }
    }

    return result;
}
