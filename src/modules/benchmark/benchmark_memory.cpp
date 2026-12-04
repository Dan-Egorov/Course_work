#include "../avl_tree.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

std::string make_key(std::size_t number) {
    std::ostringstream stream;
    stream << "k" << std::setw(12) << std::setfill('0') << number;
    return stream.str();
}

void measure_memory_child(std::size_t n) {
    std::vector<PersistentAVLTree> versions;
    versions.reserve(n + 1);

    PersistentAVLTree tree;
    versions.push_back(tree);

    for (std::size_t i = 0; i < n; i++) {
        std::string key = make_key(i);
        tree = tree.put(key, "value_" + key);
        versions.push_back(tree);
    }

    struct rusage usage {};

    if (getrusage(RUSAGE_SELF, &usage) != 0) {
        throw std::runtime_error("Memory measurement failed");
    }

    std::ofstream file("memory.csv", std::ios::app);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open memory.csv");
    }

    file << n << "," << usage.ru_maxrss << '\n';
}

int main() {
    std::ofstream file("memory.csv");
    if (!file.is_open())
        throw std::runtime_error("Cannot open memory.csv");

    file << "n,peak_rss_bytes\n";
    file.close();

    std::vector<std::size_t> sizes = {
        1000, 5000, 10000, 50000, 100000
    };

    for (std::size_t n : sizes) {
        std::cout << "Measuring memory for N = " << n << '\n';

        pid_t pid = fork();

        if (pid == -1) {
            throw std::runtime_error("Fork failed");
        }

        if (pid == 0) {
            measure_memory_child(n);
            return 0;
        }

        int status = 0;

        if (waitpid(pid, &status, 0) == -1) {
            throw std::runtime_error("Wait failed");
        }

        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            throw std::runtime_error("Memory measurement failed");
        }
    }

    std::cout << "Memory benchmark completed.\n";
    return 0;
}
