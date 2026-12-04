#include "../avl_tree.h"
#include "../persistent_hash_table.h"
#include <algorithm>
#include <fstream>
#include <chrono>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

/*
g++ modules/persistent_hash_table.cpp modules/avl_tree.cpp modules/benchmark/compare_banch_avl_hash.cpp -o banch_comp
 */

using Clock = std::chrono::steady_clock;
const int REPETITIONS = 5;

std::vector<std::string> makeKeys(int n) {
    std::vector<std::string> keys;
    keys.reserve(n);
    for (int i = 0; i < n; i++) {
        keys.push_back("key_" + std::to_string(i));
    }
    return keys;
}

std::vector<std::string> makeOrder(const std::vector<std::string>& keys, bool shuffled) {
    std::vector<std::string> order = keys;
    if (shuffled) {
        std::mt19937 generator(42);
        std::shuffle(order.begin(), order.end(), generator);
    }
    return order;
}

template <typename Function>
double measureMedian(Function function) {
    std::vector<double> results;

    for (int i = 0; i < REPETITIONS; i++) {
        auto start = Clock::now();
        function();
        auto finish = Clock::now();

        double elapsed = std::chrono::duration<double, std::milli>(finish - start).count();
        results.push_back(elapsed);
    }

    std::sort(results.begin(), results.end());
    return results[results.size() / 2];
}

// AVL
double benchmarkAVLPut(const std::vector<std::string>& order) {
    PersistentAVLTree result;

    double elapsed = measureMedian([&]() {
        PersistentAVLTree tree;
        for (const auto& key: order) {
            tree = tree.put(key, "value");
        }
        result = tree;
    });

    std::string value;
    if (!result.get(order.back(), value) || value != "value") {
        throw std::runtime_error("AVL PUT benchmark failed");
    }
    return elapsed;
}

double benchmarkAVLGet(const std::vector<std::string>& order, const std::vector<std::string>& keys) {
    PersistentAVLTree tree;
    for (const auto& key: order) {
        tree = tree.put(key, "value");
    }

    std::uint64_t found = 0;

    double elapsed = measureMedian([&]() {
        std::string value;
        std::uint64_t currentFound = 0;

        for (const auto& key: keys) {
            if (tree.get(key, value)) {
                currentFound++;
            }
        }

        found = currentFound;
    });

    if (found != keys.size()) {
        throw std::runtime_error("AVL GET benchmark failed");
    }
    return elapsed;
}

double benchmarkAVLDel(const std::vector<std::string>& order) {
    PersistentAVLTree base;

    for (const auto& key : order) {
        base = base.put(key, "value");
    }

    PersistentAVLTree result;

    double elapsed = measureMedian([&]() {
        PersistentAVLTree tree = base;
        for (const auto& key : order) {
            tree = tree.del(key);
        }
        result = tree;
    });

    std::string value;

    if (result.get(order.front(), value)) {
        throw std::runtime_error("AVL DEL benchmark failed");
    }
    return elapsed;
}

// Hash table
double benchmarkHashPut(std::vector<std::string>& order) {
    PersistentHashTable result;

    double elapsed = measureMedian([&]() {
        PersistentHashTable table;
        std::string val = "value";
        for (auto& key : order) {
            table = table.put(key, val);
        }
        result = table;
    });

    if (result.size() != order.size()) {
        throw std::runtime_error("Hash PUT benchmark failed");
    }
    return elapsed;
}

double benchmarkHashGet(std::vector<std::string>& order, std::vector<std::string>& keys) {
    PersistentHashTable table;
    std::string val = "value";

    for (auto& key : order) {
        table = table.put(key, val);
    }

    std::uint64_t found = 0;

    double elapsed = measureMedian([&]() {
        std::string value;
        std::uint64_t currentFound = 0;
        for (auto& key : keys) {
            if (table.get(key, value)) {
                currentFound++;
            }
        }
        found = currentFound;
    });

    if (found != keys.size()) {
        throw std::runtime_error("Hash GET benchmark failed");
    }

    return elapsed;
}

double benchmarkHashDel(std::vector<std::string>& order) {
    PersistentHashTable base;
    std::string value = "value";

    for (auto& key : order) {
        base = base.put(key, value);
    }

    PersistentHashTable result;

    double elapsed = measureMedian([&]() {
        PersistentHashTable table = base;
        for (auto& key : order) {
            table = table.del(key);
        }
        result = table;
    });

    if (!result.empty()) {
        throw std::runtime_error("Hash DEL benchmark failed");
    }
    return elapsed;
}

int main() {
    std::ofstream file("comparing.csv");
    if (!file.is_open()) throw std::runtime_error("Cannot open file");

    const std::vector<int> sizes = {1000, 5000, 10000, 50000};
    file << "Order,N,Structure,PUT_ms,GET_ms,DEL_ms\n";

    for (int n : sizes) {
        auto keys = makeKeys(n);

        for (bool shuffled : {false, true}) {
            auto order = makeOrder(keys, shuffled);
            std::string orderName = shuffled ? "random" : "sorted";

            double avlPut = benchmarkAVLPut(order);
            double avlGet = benchmarkAVLGet(order, keys);
            double avlDel = benchmarkAVLDel(order);
            double hashPut = benchmarkHashPut(order);
            double hashGet = benchmarkHashGet(order, keys);
            double hashDel = benchmarkHashDel(order);

            file
                << orderName << ","
                << n << ",AVL,"
                << avlPut << ","
                << avlGet << ","
                << avlDel << "\n";

            file
                << orderName << ","
                << n << ",Hash,"
                << hashPut << ","
                << hashGet << ","
                << hashDel << "\n";
        }
    }

    file.close();
    return 0;
}
