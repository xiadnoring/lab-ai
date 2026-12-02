#include <cstring>
#include <iostream>

#include "test_util.h"

bool run_astar_tests();
bool run_case_tests();
bool run_evolution_tests();
bool run_reroute_tests();
bool run_v2_tests();

int main(int argc, char** argv) {
    // the run supports a filter: rebalancer_tests astar|case|evo|reroute|v2 (no argument means all)
    const char* filter = argc > 1 ? argv[1] : nullptr;
    const bool wantAll = filter == nullptr;

    bool ok = true;
    if (wantAll || std::strcmp(filter, "astar") == 0) {
        ok &= run_astar_tests();
    }
    if (wantAll || std::strcmp(filter, "case") == 0) {
        ok &= run_case_tests();
    }
    if (wantAll || std::strcmp(filter, "evo") == 0) {
        ok &= run_evolution_tests();
    }
    if (wantAll || std::strcmp(filter, "reroute") == 0) {
        ok &= run_reroute_tests();
    }
    if (wantAll || std::strcmp(filter, "v2") == 0) {
        ok &= run_v2_tests();
    }

    const int failures = test_failures();
    if (failures == 0 && ok) {
        std::cout << "all tests passed\n";
        return 0;
    }
    std::cout << failures << " test(s) failed\n";
    return 1;
}
