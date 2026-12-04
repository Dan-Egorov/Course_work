#include "../avl_tree.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

constexpr unsigned int SEED = 42;
constexpr int REPETITIONS = 11;
constexpr int WARMUP_OPERATIONS = 100;
constexpr int OPERATIONS_PER_REPETITION = 10000;

using Clock = std::chrono::steady_clock;

std::string make_key(std::size_t number) {
    std::ostringstream stream;
    stream << "k" << std::setw(12) << std::setfill('0') << number;
    return stream.str();
}

std::vector<std::string> generate_keys(std::size_t n) {
    std::vector<std::string> keys;
    keys.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        keys.push_back(make_key(i));
    }
    return keys;
}

PersistentAVLTree build_tree(const std::vector<std::string>& keys) {
    PersistentAVLTree tree;
    for (const std::string& key : keys) {
        tree = tree.put(key, "value_" + key);
    }
    return tree;
}

template <typename Operation>
double measure_operation(Operation operation) {
    for (int i = 0; i < WARMUP_OPERATIONS; ++i) {
        operation(static_cast<std::size_t>(i));
    }

    const auto start = Clock::now();
    for (int i = 0; i < OPERATIONS_PER_REPETITION; ++i) {
        operation(static_cast<std::size_t>(i));
    }
    const auto finish = Clock::now();

    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(finish - start).count();
    return static_cast<double>(elapsed) / OPERATIONS_PER_REPETITION;
}

void write_result(std::ofstream& file, std::size_t n, const std::string& operation,
                  int repetition, double time_ns) {
    file << n << ',' << operation << ',' << repetition << ','
         << std::fixed << std::setprecision(2) << time_ns << '\n';
}

void benchmark_tree(std::ofstream& file, const PersistentAVLTree& tree, const std::vector<std::string>& keys) {
    const std::size_t n = keys.size();

    std::vector<std::string> new_keys;
    std::vector<std::string> missing_keys;
    new_keys.reserve(OPERATIONS_PER_REPETITION);
    missing_keys.reserve(OPERATIONS_PER_REPETITION);

    for (int i = 0; i < OPERATIONS_PER_REPETITION; ++i) {
        new_keys.push_back("new_" + make_key(i));
        missing_keys.push_back("missing_" + make_key(i));
    }

    std::vector<std::size_t> access_indices;
    access_indices.reserve(OPERATIONS_PER_REPETITION);

    std::mt19937 rng(SEED + static_cast<unsigned int>(n));
    std::uniform_int_distribution<std::size_t> distribution(0, n - 1);

    for (int i = 0; i < OPERATIONS_PER_REPETITION; ++i) {
        access_indices.push_back(distribution(rng));
    }

    for (int rep = 1; rep <= REPETITIONS; ++rep) {
        bool valid = true;
        double time = measure_operation([&](std::size_t i) {
            PersistentAVLTree result = tree.put(new_keys[i], "new_value");
            std::string value;
            valid = valid && result.get(new_keys[i], value) && value == "new_value";
        });

        if (!valid) throw std::runtime_error("PUT-new benchmark failed");
        write_result(file, n, "PUT-new", rep, time);
    }

    for (int rep = 1; rep <= REPETITIONS; ++rep) {
        bool valid = true;
        double time = measure_operation([&](std::size_t i) {
            PersistentAVLTree result = tree.put(keys[access_indices[i]], "updated_value");
            std::string value;
            valid = valid && result.get(keys[access_indices[i]], value) && value == "updated_value";
        });

        if (!valid) throw std::runtime_error("PUT-existing benchmark failed");
        write_result(file, n, "PUT-existing", rep, time);
    }

    for (int rep = 1; rep <= REPETITIONS; ++rep) {
        bool valid = true;
        double time = measure_operation([&](std::size_t i) {
            std::string value;
            valid = valid && tree.get(keys[access_indices[i]], value) &&
                    value == "value_" + keys[access_indices[i]];
        });

        if (!valid) throw std::runtime_error("GET-hit benchmark failed");
        write_result(file, n, "GET-hit", rep, time);
    }

    for (int rep = 1; rep <= REPETITIONS; ++rep) {
        bool valid = true;
        double time = measure_operation([&](std::size_t i) {
            std::string value;
            valid = valid && !tree.get(missing_keys[i], value);
        });

        if (!valid) throw std::runtime_error("GET-miss benchmark failed");
        write_result(file, n, "GET-miss", rep, time);
    }

    for (int rep = 1; rep <= REPETITIONS; ++rep) {
        bool valid = true;
        double time = measure_operation([&](std::size_t i) {
            PersistentAVLTree result = tree.del(keys[access_indices[i]]);
            std::string value;
            valid = valid && !result.get(keys[access_indices[i]], value);
        });

        if (!valid) throw std::runtime_error("DEL-hit benchmark failed");
        write_result(file, n, "DEL-hit", rep, time);
    }

    for (int rep = 1; rep <= REPETITIONS; ++rep) {
        bool valid = true;
        double time = measure_operation([&](std::size_t i) {
            PersistentAVLTree result = tree.del(missing_keys[i]);
            std::string value;
            valid = valid && result.get(keys[0], value) &&
                    value == "value_" + keys[0];
        });

        if (!valid) throw std::runtime_error("DEL-miss benchmark failed");
        write_result(file, n, "DEL-miss", rep, time);
    }
}

int main() {
    std::ofstream file("timing.csv");

    if (!file.is_open()) {
        std::cerr << "Cannot open timing.csv\n";
        return 1;
    }

    file << "n,operation,repetition,time_ns\n";

    const std::vector<std::size_t> sizes = {
        1000, 5000, 10000, 50000, 100000
    };

    for (std::size_t n : sizes) {
        std::cout << "N = " << n << '\n';

        const auto keys = generate_keys(n);
        PersistentAVLTree tree = build_tree(keys);

        benchmark_tree(file, tree, keys);
        file.flush();
    }

    std::cout << "Timing benchmark completed.\n";
    return 0;
}