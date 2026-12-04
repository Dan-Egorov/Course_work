#pragma once
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

class HashTable {
private:
    std::vector<std::vector<std::pair<std::string, std::string>>> buckets;
    std::size_t count;

    std::size_t hashKey(std::string key);
    void rehash();

public:
    HashTable();

    void put(std::string key, std::string value);
    bool get(std::string key, std::string& value);
    bool del(std::string key);

    std::size_t size();
    bool empty();

    std::vector<std::pair<std::string, std::string>> get_all();
};
