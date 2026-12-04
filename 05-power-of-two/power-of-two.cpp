// Power-of-two strides
//
// Transpose an N x N matrix of floats. N = 1024 vs N = 1025: the bigger
// matrix does more work, but can be much faster.
//
// Reading a column means jumping N * 4 bytes between elements. When that
// stride is a power of two (4096 bytes for N = 1024), every element of the
// column maps to the same L1/L2 cache set. The cache can hold only a few
// lines per set, so they keep evicting each other. With N = 1025 the
// stride is 4100 bytes and the lines spread across different sets.
//
// Build:  g++ -std=c++20 -O2 power_of_two.cpp -o power_of_two
// Run:    ./power_of_two

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

__attribute__((noinline)) void transpose(const float* src, float* dst, int n) {
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            dst[j * n + i] = src[i * n + j];
}

double ms_per_transpose(int n, int reps) {
    std::vector<float> a(std::size_t(n) * n, 1.0f), b(std::size_t(n) * n);
    std::vector<double> t;
    for (int r = 0; r < 7; ++r) {
        auto s = std::chrono::steady_clock::now();
        for (int k = 0; k < reps; ++k) transpose(a.data(), b.data(), n);
        auto e = std::chrono::steady_clock::now();
        t.push_back(std::chrono::duration<double, std::milli>(e - s).count() / reps);
    }
    std::sort(t.begin(), t.end());
    return t[3];
}

int main() {
    const int sizes[] = {1000, 1023, 1024, 1025, 2047, 2048, 2049};
    std::printf("%-8s %12s %16s\n", "N", "ms", "ns per element");
    for (int n : sizes) {
        int reps = n < 1500 ? 20 : 5;
        double ms = ms_per_transpose(n, reps);
        std::printf("%-8d %12.2f %16.2f\n", n, ms, ms * 1e6 / (double(n) * n));
    }
}
