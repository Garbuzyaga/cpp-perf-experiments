// How much does it cost to ask what time it is?
//
// For each clock: the cost of one call (many calls in a loop) and the
// resolution (smallest non-zero step between two readings).
//
// steady_clock / system_clock go through the OS: clock_gettime via vDSO on
// Linux, QueryPerformanceCounter / GetSystemTimePreciseAsFileTime on
// Windows. rdtsc reads the CPU's time stamp counter directly, rdtscp also
// waits for earlier instructions to finish.
//
// Build:  g++ -std=c++20 -O2 clock_cost.cpp -o clock_cost
// Run:    ./clock_cost

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <x86intrin.h>

template <typename Fn>
double ns_per_call(Fn read, int calls = 10'000'000) {
    std::vector<double> t;
    for (int r = 0; r < 5; ++r) {
        std::uint64_t sink = 0;
        auto s = std::chrono::steady_clock::now();
        for (int i = 0; i < calls; ++i) sink += read();
        auto e = std::chrono::steady_clock::now();
        asm volatile("" : : "r"(sink));
        t.push_back(std::chrono::duration<double, std::nano>(e - s).count() / calls);
    }
    std::sort(t.begin(), t.end());
    return t[2];
}

// Smallest non-zero difference between two consecutive readings, in ticks.
// Limited to ~0.5 s, because some clocks tick only every millisecond or so.
template <typename Fn>
std::uint64_t min_step(Fn read) {
    std::uint64_t best = ~0ull;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
    for (int i = 0; i < 100'000 && std::chrono::steady_clock::now() < deadline; ++i) {
        std::uint64_t a = read(), b = read();
        while (b == a) b = read();
        best = std::min(best, b - a);
    }
    return best;
}

template <typename Clock>
std::uint64_t ticks() {
    return std::uint64_t(Clock::now().time_since_epoch().count());
}

template <typename Clock>
void report(const char* name) {
    double cost = ns_per_call(ticks<Clock>);
    double ns_per_tick = 1e9 * double(Clock::period::num) / double(Clock::period::den);
    double res = double(min_step(ticks<Clock>)) * ns_per_tick;
    std::printf("%-16s %8.1f ns/call   resolution %8.1f ns\n", name, cost, res);
}

int main() {
    report<std::chrono::steady_clock>("steady_clock");
    report<std::chrono::system_clock>("system_clock");

    auto tsc = [] { return std::uint64_t(__rdtsc()); };
    auto tscp = [] { unsigned aux; return std::uint64_t(__rdtscp(&aux)); };

    // Measure TSC frequency against steady_clock to convert ticks to ns.
    auto s0 = std::chrono::steady_clock::now();
    std::uint64_t c0 = __rdtsc();
    while (std::chrono::steady_clock::now() - s0 < std::chrono::milliseconds(200)) {}
    std::uint64_t c1 = __rdtsc();
    auto s1 = std::chrono::steady_clock::now();
    double ghz = double(c1 - c0) / std::chrono::duration<double, std::nano>(s1 - s0).count();

    std::printf("%-16s %8.1f ns/call   resolution %8.1f ns\n", "rdtsc",
                ns_per_call(tsc), double(min_step(tsc)) / ghz);
    std::printf("%-16s %8.1f ns/call   resolution %8.1f ns\n", "rdtscp",
                ns_per_call(tscp), double(min_step(tscp)) / ghz);
    std::printf("\nTSC frequency: %.2f GHz\n", ghz);
}
