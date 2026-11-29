// Standalone documentation example; not part of the graded build targets.
// Include the real controller while giving its demonstration main another name.
#define main coursework_debug_main
#include "../src/debug/main.cpp"
#undef main

#include <climits>
#include <stdexcept>

namespace app {
namespace {

void verify(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

}  // namespace

int verify_q4() {
    {
        debug::LegacyDispatcher dispatcher({{"S1", 3}, {"S2", 5}});
        verify(dispatcher.submit("O1", 2).station_id == "S1", "initial dispatch");
        verify(!dispatcher.submit("O2", 6).accepted, "insufficient stock accepted");
        verify(dispatcher.stock("S1") == 1 && dispatcher.busy("S1") &&
                   dispatcher.stock("S2") == 5 && !dispatcher.busy("S2"),
               "insufficient-stock rejection changed state");
        std::cout << "PASS insufficient stock\n";
        verify(dispatcher.complete("S1"), "completion failed");
        verify(dispatcher.submit("O3", 1).station_id == "S1" &&
                   dispatcher.stock("S1") == 0 && dispatcher.busy("S1"),
               "exact-stock dispatch failed");
        std::cout << "PASS exact stock\n";
    }
    {
        debug::LegacyDispatcher dispatcher({{"S1", 3}, {"S2", 5}});
        verify(dispatcher.submit("O1", 3).station_id == "S1", "occupy first station");
        verify(dispatcher.submit("O2", 5).station_id == "S2" &&
                   dispatcher.stock("S1") == 0 && dispatcher.busy("S1") &&
                   dispatcher.stock("S2") == 0 && dispatcher.busy("S2"),
               "busy first station was not skipped");
        std::cout << "PASS busy station skipped\n";
        verify(!dispatcher.submit("O3", 1).accepted &&
                   dispatcher.stock("S1") == 0 && dispatcher.busy("S1") &&
                   dispatcher.stock("S2") == 0 && dispatcher.busy("S2"),
               "all-busy rejection changed state");
        std::cout << "PASS no idle station\n";
    }
    {
        debug::LegacyDispatcher dispatcher({{"S1", 3}, {"S2", 5}});
        for (const int quantity : {0, -1, INT_MIN}) {
            verify(!dispatcher.submit("BAD", quantity).accepted &&
                       dispatcher.stock("S1") == 3 && !dispatcher.busy("S1") &&
                       dispatcher.stock("S2") == 5 && !dispatcher.busy("S2"),
                   "invalid-quantity rejection changed state");
        }
        std::cout << "PASS invalid quantities\n";
    }
    {
        debug::LegacyDispatcher dispatcher({{"S1", 1}, {"S2", 5}});
        verify(!dispatcher.submit("O1", 2).accepted &&
                   dispatcher.stock("S1") == 1 && !dispatcher.busy("S1") &&
                   dispatcher.stock("S2") == 5 && !dispatcher.busy("S2"),
               "first idle station must reject without scanning later stations");
        verify(dispatcher.submit("O2", 1).station_id == "S1" &&
                   dispatcher.submit("O3", 5).station_id == "S2",
               "dispatch after rejection failed");
        std::cout << "PASS first-idle rejection and retry\n";
    }
    std::cout << "Q4 BOUNDARY 6/6\n";
    return 0;
}

}  // namespace app

int main() {
    try {
        return app::verify_q4();
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
