#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include "../modules/VersionControl.h"

std::vector<std::string> reader(std::string line) {
    std::vector<std::string> args;
    std::istringstream stream(line);
    std::string word;
    while (stream >> word) {
        args.push_back(word);
    }
    return args;
}

bool is_number(std::string s) {
    if (s.empty()) return false;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
    }
    return true;
}

bool valid_string(std::string s) {
    if (s.empty() || s.size() > 64) return false;
    for (char c : s) {
        bool valid = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '_' || c == '-';
        if (!valid) return false;
    }
    return true;
}

void parser(std::vector<std::string> args, VersionControl& vc) {
    if (args.empty()) {
        std::cout << "Error: INPUT" << '\n';
        return;
    }

    std::string cmd = args[0];
    int expected = 0;

    if (cmd == "PUT" || cmd == "READ" || cmd == "DIFF") expected = 3;
    else if (cmd == "DEL" || cmd == "GET" || cmd == "COMMIT" ||
             cmd == "BRANCH" || cmd == "CHECKOUT" || cmd == "MERGE") expected = 2;
    else {
        std::cout << "Error: COMMAND" << '\n';
        return;
    }

    if (args.size() != expected) {
        std::cout << "Error: INPUT" << '\n';
        return;
    }

    for (std::size_t i = 1; i < args.size(); i++) {
        if (!valid_string(args[i])) {
            std::cout << "Error: INPUT" << '\n';
            return;
        }
    }

    if (cmd == "PUT") {
        vc.put(args[1], args[2]);
        std::cout << "OK" << '\n';
    }
    else if (cmd == "DEL") {
        if (vc.del(args[1])) std::cout << "OK" << '\n';
        else std::cout << "Error: NOT_FOUND" << '\n';
    }
    else if (cmd == "GET") {
        std::string value = vc.get(args[1]);
        if (value != "NONE") std::cout << "VALUE " << value << '\n';
        else std::cout << "NONE" << '\n';
    }
    else if (cmd == "COMMIT") {
        if (vc.commit(args[1])) std::cout << "OK" << '\n';
        else std::cout << "Error: EXISTS" << '\n';
    }
    else if (cmd == "BRANCH") {
        if (vc.branch(args[1])) std::cout << "OK" << '\n';
        else std::cout << "Error: EXISTS" << '\n';
    }
    else if (cmd == "CHECKOUT") {
        if (vc.checkout(args[1])) std::cout << "OK" << '\n';
        else std::cout << "Error: NOT_FOUND" << '\n';
    }
    else if (cmd == "READ") {
        std::string value;
        if (!vc.has_commit(args[1])) std::cout << "Error: NOT_FOUND" << '\n';
        else if (vc.read(args[1], args[2], value)) std::cout << "VALUE " << value << '\n';
        else std::cout << "NONE" << '\n';
    }
    else if (cmd == "DIFF") {
        if (!vc.has_commit(args[1]) || !vc.has_commit(args[2])) {
            std::cout << "Error: NOT_FOUND" << '\n';
            return;
        }

        std::vector<DiffEntry> output = vc.diff(args[1], args[2]);
        std::cout << "ITEMS " << output.size() << '\n';

        for (const DiffEntry& entry : output) {
            if (entry.type == "ADD") {
                std::cout << "ADD " << entry.key << " " << entry.new_value << '\n';
            }
            else if (entry.type == "DEL") {
                std::cout << "DEL " << entry.key << " " << entry.old_value << '\n';
            }
            else if (entry.type == "MOD") {
                std::cout << "MOD " << entry.key << " " << entry.old_value << " " << entry.new_value << '\n';
            }
        }
    }
    else if (cmd == "MERGE") {
        MergeResult result = vc.merge(args[1]);
        if (result == MergeResult::SUCCESS) std::cout << "OK" << '\n';
        else if (result == MergeResult::NOT_FOUND) std::cout << "Error: NOT_FOUND" << '\n';
        else if (result == MergeResult::STATE) std::cout << "Error: STATE" << '\n';
    }
}

int main() {
    std::cout << "Course work for option 5.2, created by Egorov Danila." << '\n';
    std::string line;

    if (!std::getline(std::cin, line)) {
        std::cout << "Error: INPUT" << '\n';
        return 0;
    }

    std::vector<std::string> mode_args = reader(line);
    if (mode_args.size() != 1 || !is_number(mode_args[0])) {
        std::cout << "Error: INPUT" << '\n';
        return 0;
    }

    int mode;
    try {
        mode = std::stoi(mode_args[0]);
    }
    catch (...) {
        std::cout << "Error: INPUT" << '\n';
        return 0;
    }

    if (mode == 6) {
        std::cout << "INFORM" << '\n';
        std::cout << "PUT key value - add or update a pair." << '\n';
        std::cout << "DEL key - delete a pair." << '\n';
        std::cout << "GET key - get a value from the working state." << '\n';
        std::cout << "COMMIT cid - save the current state as a commit." << '\n';
        std::cout << "BRANCH name - create a new branch." << '\n';
        std::cout << "CHECKOUT name - switch to another branch." << '\n';
        std::cout << "READ cid key - read a value from a commit." << '\n';
        std::cout << "DIFF a b - compare two commits." << '\n';
        std::cout << "MERGE name - merge another branch into the current branch." << '\n';
        return 0;
    }
    if (mode != 1) {
        std::cout << "Error: COMMAND" << '\n';
        return 0;
    }

    if (!std::getline(std::cin, line)) {
        std::cout << "Error: INPUT" << '\n';
        return 0;
    }

    std::vector<std::string> q_args = reader(line);
    if (q_args.size() != 1) {
        std::cout << "Error: INPUT" << '\n';
        return 0;
    }

    std::string q_string = q_args[0];
    bool negative = false;

    if (!q_string.empty() && q_string[0] == '-') {
        negative = true;
        q_string.erase(0, 1);
    }

    if (!is_number(q_string)) {
        std::cout << "Error: INPUT" << '\n';
        return 0;
    }

    if (negative) {
        bool is_zero = true;
        for (char c : q_string) {
            if (c != '0') {
                is_zero = false;
                break;
            }
        }
        if (!is_zero) {
            std::cout << "Error: INPUT" << '\n';
            return 0;
        }
    }

    unsigned long long q;
    try {
        q = std::stoull(q_string);
    }
    catch (...) {
        std::cout << "Error: INPUT" << '\n';
        return 0;
    }

    VersionControl versioncontrol;
    for (unsigned long long i = 0; i < q; i++) {
        if (!std::getline(std::cin, line)) {
            std::cout << "Error: INPUT" << '\n';
            return 0;
        }
        std::vector<std::string> args = reader(line);
        parser(args, versioncontrol);
    }

    return 0;
}
