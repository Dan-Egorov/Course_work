#include "../VersionControl.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using Clock = std::chrono::steady_clock;
constexpr int REPETITIONS = 11;

const std::vector<int> N_VALUES = {1000, 5000, 10000, 50000, 100000};
const std::vector<int> C_VALUES = {3, 10, 100, 500, 1000};
const std::vector<int> B_VALUES = {1, 10, 100, 500, 1000};

const std::vector<int> DIFF_B_VALUES = {2, 10, 100, 500, 1000};
const std::vector<int> MERGE_B_VALUES = {2, 10, 100, 500, 1000};

constexpr int BASE_N = 10000;
constexpr int BASE_C = 100;
constexpr int BASE_B = 100;

std::string commit_id(int i) {
    return "commit_" + std::to_string(i);
}

std::string branch_id(int i) {
    return "branch_" + std::to_string(i);
}

void fill_tree(VersionControl& vc, int n) {
    for (int i = 0; i < n; ++i) {
        vc.put("key_" + std::to_string(i), "value_" + std::to_string(i));
    }
}

// C включает начальный коммит 0.
void create_commits(VersionControl& vc, int c) {
    for (int i = 1; i < c; ++i) {
        vc.commit(commit_id(i));
    }
}

// B включает начальную ветку main.
void create_branches(VersionControl& vc, int b) {
    for (int i = 1; i < b; ++i) {
        vc.branch(branch_id(i));
    }
}

void prepare_standard(VersionControl& vc, int n, int c, int b) {
    fill_tree(vc, n);
    create_commits(vc, c);
    create_branches(vc, b);
}

// Измерение
void write_result(std::ofstream& file, const std::string& operation, const std::string& axis, int value, int repetition,
                  long long time_ns) {
    file << operation << ','
         << axis << ','
         << value << ','
         << repetition << ','
         << time_ns << '\n';
}

template <typename Setup, typename Operation>
void measure_one(std::ofstream& file, const std::string& operation_name, const std::string& axis, int value, int repetition,
                 Setup setup, Operation operation) {
    VersionControl vc;
    setup(vc);

    auto start = Clock::now();
    bool success = operation(vc);
    auto finish = Clock::now();

    if (!success) {
        throw std::runtime_error(operation_name + " benchmark failed");
    }

    long long elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(finish - start).count();
    write_result(file, operation_name, axis, value, repetition, elapsed);
}

// READ
void benchmark_read(std::ofstream& file) {
    // READ(N)
    for (int n : N_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "READ", "N", n, rep,
                [&](VersionControl& vc) {
                    prepare_standard(vc, n, BASE_C, BASE_B);
                },
                [&](VersionControl& vc) {
                    std::string value;
                    return vc.read(commit_id(BASE_C - 1),
                                   "key_" + std::to_string(n / 2), value)
                           && value == "value_" + std::to_string(n / 2);
                }
            );
        }
    }

    // READ(C)
    for (int c : C_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "READ", "C", c, rep,
                [&](VersionControl& vc) {
                    prepare_standard(vc, BASE_N, c, BASE_B);
                },
                [&](VersionControl& vc) {
                    std::string value;
                    return vc.read(commit_id(c - 1), "key_5000", value)
                           && value == "value_5000";
                }
            );
        }
    }

    // READ(B)
    for (int b : B_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "READ", "B", b, rep,
                [&](VersionControl& vc) {
                    prepare_standard(vc, BASE_N, BASE_C, b);
                },
                [&](VersionControl& vc) {
                    std::string value;
                    return vc.read(commit_id(BASE_C - 1), "key_5000", value)
                           && value == "value_5000";
                }
            );
        }
    }
}

// COMMIT
void benchmark_commit(std::ofstream& file) {
    // COMMIT(C)
    for (int c : C_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "COMMIT", "C", c, rep,
                [&](VersionControl& vc) {
                    prepare_standard(vc, BASE_N, c, BASE_B);
                },
                [&](VersionControl& vc) {
                    return vc.commit("measured_commit");
                }
            );
        }
    }

    // COMMIT(B)
    for (int b : B_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "COMMIT", "B", b, rep,
                [&](VersionControl& vc) {
                    prepare_standard(vc, BASE_N, BASE_C, b);
                },
                [&](VersionControl& vc) {
                    return vc.commit("measured_commit");
                }
            );
        }
    }
}

// BRANCH
void benchmark_branch(std::ofstream& file) {
    // BRANCH(C)
    for (int c : C_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "BRANCH", "C", c, rep,
                [&](VersionControl& vc) {
                    prepare_standard(vc, BASE_N, c, BASE_B);
                },
                [&](VersionControl& vc) {
                    return vc.branch("measured_branch");
                }
            );
        }
    }

    // BRANCH(B)
    for (int b : B_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "BRANCH", "B", b, rep,
                [&](VersionControl& vc) {
                    prepare_standard(vc, BASE_N, BASE_C, b);
                },
                [&](VersionControl& vc) {
                    return vc.branch("measured_branch");
                }
            );
        }
    }
}

// CHECKOUT
void benchmark_checkout(std::ofstream& file) {
    // CHECKOUT(C)
    for (int c : C_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "CHECKOUT", "C", c, rep,
                [&](VersionControl& vc) {
                    prepare_standard(vc, BASE_N, c, BASE_B);
                },
                [&](VersionControl& vc) {
                    return vc.checkout(branch_id(1));
                }
            );
        }
    }

    // CHECKOUT(B)
    for (int b : B_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "CHECKOUT", "B", b, rep,
                [&](VersionControl& vc) {
                    prepare_standard(vc, BASE_N, BASE_C, b);
                },
                [&](VersionControl& vc) {
                    if (b == 1) {
                        return vc.checkout("main");
                    }
                    return vc.checkout(branch_id(b - 1));
                }
            );
        }
    }
}

// DIFF
// A содержит N элементов, B содержит N / 2 элементов.
void prepare_diff(VersionControl& vc, int n, int c, int b) {
    vc.branch("diff_branch");

    fill_tree(vc, n);
    vc.commit("diff_A");

    for (int i = 0; i < c - 3; ++i) {
        vc.commit("extra_" + std::to_string(i));
    }

    for (int i = 2; i < b; ++i) {
        vc.branch(branch_id(i));
    }

    vc.checkout("diff_branch");
    fill_tree(vc, n / 2);
    vc.commit("diff_B");
}

void benchmark_diff(std::ofstream& file) {
    // DIFF(N)
    for (int n : N_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "DIFF", "N", n, rep,
                [&](VersionControl& vc) {
                    prepare_diff(vc, n, BASE_C, BASE_B);
                },
                [&](VersionControl& vc) {
                    return !vc.diff("diff_A", "diff_B").empty();
                }
            );
        }
    }

    // DIFF(C)
    for (int c : C_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "DIFF", "C", c, rep,
                [&](VersionControl& vc) {
                    prepare_diff(vc, BASE_N, c, BASE_B);
                },
                [&](VersionControl& vc) {
                    return !vc.diff("diff_A", "diff_B").empty();
                }
            );
        }
    }

    // DIFF(B)
    for (int b : DIFF_B_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "DIFF", "B", b, rep,
                [&](VersionControl& vc) {
                    prepare_diff(vc, BASE_N, BASE_C, b);
                },
                [&](VersionControl& vc) {
                    return !vc.diff("diff_A", "diff_B").empty();
                }
            );
        }
    }
}

// MERGE
// target является потомком main. C включает начальный коммит 0.
void prepare_merge(VersionControl& vc, int n, int c, int b) {
    fill_tree(vc, n);
    vc.commit("merge_base");
    vc.branch("target");

    for (int i = 2; i < b; ++i) {
        vc.branch(branch_id(i));
    }

    vc.checkout("target");

    for (int i = 0; i < c - 2; ++i) {
        vc.commit("target_commit_" + std::to_string(i));
    }

    vc.checkout("main");
}

void benchmark_merge(std::ofstream& file) {
    // MERGE(N)
    for (int n : N_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "MERGE", "N", n, rep,
                [&](VersionControl& vc) {
                    prepare_merge(vc, n, BASE_C, BASE_B);
                },
                [&](VersionControl& vc) {
                    return vc.merge("target") == MergeResult::SUCCESS;
                }
            );
        }
    }

    // MERGE(C)
    for (int c : C_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "MERGE", "C", c, rep,
                [&](VersionControl& vc) {
                    prepare_merge(vc, BASE_N, c, BASE_B);
                },
                [&](VersionControl& vc) {
                    return vc.merge("target") == MergeResult::SUCCESS;
                }
            );
        }
    }

    // MERGE(B)
    for (int b : MERGE_B_VALUES) {
        for (int rep = 0; rep < REPETITIONS; ++rep) {
            measure_one(file, "MERGE", "B", b, rep,
                [&](VersionControl& vc) {
                    prepare_merge(vc, BASE_N, BASE_C, b);
                },
                [&](VersionControl& vc) {
                    return vc.merge("target") == MergeResult::SUCCESS;
                }
            );
        }
    }
}

int main() {
    std::ofstream file("version_benchmark.csv");

    if (!file.is_open()) {
        std::cerr << "Cannot create CSV file\n";
        return 1;
    }

    file << "operation,axis,value,repetition,time_ns\n";

    benchmark_read(file);
    benchmark_commit(file);
    benchmark_branch(file);
    benchmark_checkout(file);
    benchmark_diff(file);
    benchmark_merge(file);

    file.close();

    std::cout << "Benchmark completed.\n";
    std::cout << "Results: version_benchmark.csv\n";

    return 0;
}