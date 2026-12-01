#include "rigid.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
constexpr float Guard = -123456.0f;
using Axis = std::array<std::vector<float>, 3>;
using Clock = std::chrono::steady_clock;
constexpr rigid::Transform Rotate90{{{0, -1, 0, 8}, {1, 0, 0, -4}, {0, 0, 1, 2}}};
constexpr rigid::Transform Dense{{
    {0.36f, -0.48f, 0.8f, 10},
    {0.8f, 0.6f, 0, -3},
    {-0.48f, 0.64f, 0.6f, 1}
}};

Axis axes(std::size_t n, float value = Guard) {
    return {std::vector<float>(n, value), std::vector<float>(n, value), std::vector<float>(n, value)};
}
rigid::ReadCloud read(const Axis& a, std::size_t off) {
    return {a[0].data() + off, a[1].data() + off, a[2].data() + off};
}
rigid::WriteCloud write(Axis& a, std::size_t off) {
    return {a[0].data() + off, a[1].data() + off, a[2].data() + off};
}
void check(bool ok, const char* msg) {
    if (!ok) throw std::runtime_error(msg);
}
void fill(Axis& a, std::size_t off, std::size_t n) {
    std::mt19937 rng(48357);
    for (auto& axis : a)
        for (std::size_t i = 0; i < n; ++i)
            axis[off+i] = static_cast<float>(static_cast<int>(rng() % 8192U) - 4096) / 32.0f;
}
void verify(rigid::Kernel k) {
    k({}, {}, 0, Rotate90);
    constexpr std::size_t sizes[] = {0, 1, 2, 7, 8, 9, 15, 16, 17, 31, 32, 33, 257, 1009};
    for (auto n : sizes) {
        for (std::size_t off = 1; off <= 8; ++off) {
            auto input = axes(off+n), output = axes(off+n+1);
            fill(input, off, n);
            for (const auto& t : {Rotate90, Dense}) {
                k(read(input, off), write(output, off), n, t);
                auto in_place = input;
                for (auto& axis : in_place) axis.push_back(Guard);
                k(read(in_place, off), write(in_place, off), n, t);
                check(in_place == output, "in-place output or guards differ");
                for (unsigned r = 0; r < 3; ++r) {
                    const auto& v = output[r];
                    for (std::size_t i = 0; i < off; ++i) check(v[i] == Guard, "leading guard overwritten");
                    check(v[off+n] == Guard, "trailing guard overwritten");
                    for (std::size_t i = off; i < off+n; ++i) {
                        const auto& m = t.row[r];
                        const double expected = double(m[0])*input[0][i] + double(m[1])*input[1][i]
                                              + double(m[2])*input[2][i] + double(m[3]);
                        check(std::abs(double(v[i]) - expected) < 0.00005, "double reference mismatch");
                    }
                }
            }
            k(read(input, off), write(output, off), n, Rotate90);
            for (std::size_t i = off; i < off+n; ++i) {
                check(output[0][i] == 8.0f - input[1][i], "90-degree X mismatch");
                check(output[1][i] == input[0][i] - 4.0f, "90-degree Y mismatch");
                check(output[2][i] == input[2][i] + 2.0f, "90-degree Z mismatch");
            }
        }
    }
}
unsigned size_arg(std::string_view s, unsigned limit) {
    unsigned v = 0;
    const auto result = std::from_chars(s.data(), s.data()+s.size(), v);
    if (s.empty() || result.ec != std::errc{} || result.ptr != s.data()+s.size() || !v || v > limit)
        throw std::runtime_error("expected a positive integer within the documented range");
    return v;
}
double sample(rigid::Kernel k, const Axis& input, Axis& output, std::size_t n, unsigned reps) {
    const auto s = Clock::now();
    for (unsigned i = 0; i < reps; ++i)
        k(read(input, 0), write(output, 0), n, Dense);
    return std::chrono::duration<double>(Clock::now() - s).count();
}
void report(const char* label, std::array<double, 7> seconds, std::size_t n, unsigned reps, double hash) {
    std::sort(seconds.begin(), seconds.end());
    const double rate = static_cast<double>(n) * reps / seconds[3];
    std::cout << label << ',' << n << ',' << reps << ',' << std::setprecision(9) << seconds[3]
              << ',' << rate/1e6 << ',' << rate*24/1e9 << ',' << hash << '\n';
}
double checksum(const Axis& output) {
    double s = 0;
    for (const auto& axis : output) for (float p : axis) s += p;
    return s;
}
}

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string_view(argv[1]) == "test") {
            verify(&rigid::scalar);
            if (auto f = rigid::avx2()) verify(f);
            verify(rigid::choose());
            std::cout << "PASS: scalar, " << (rigid::has_avx2() ? "AVX2, " : "AVX2 skipped, ")
                      << "auto-dispatch; 14 lengths x 8 offsets x 2 transforms per kernel\n";
            return 0;
        }
        if (argc == 4 && std::string_view(argv[1]) == "bench") {
            const auto n = size_arg(argv[2], 8'000'000);
            const auto reps = size_arg(argv[3], 10'000);
            check(std::uint64_t(n)*reps <= 2'000'000'000ULL, "batch x repeats limit exceeded");
            auto input = axes(n), slow_out = axes(n);
            fill(input, 0, n);
            const auto f = rigid::avx2();
            auto fast_out = axes(f ? n : 0);
            sample(&rigid::scalar, input, slow_out, n, 2);
            if (f) sample(f, input, fast_out, n, 2);
            std::array<double, 7> slow{}, fast{};
            for (unsigned i = 0; i < slow.size(); ++i) {
                if (f && i%2) fast[i] = sample(f, input, fast_out, n, reps);
                slow[i] = sample(&rigid::scalar, input, slow_out, n, reps);
                if (f && !(i%2)) fast[i] = sample(f, input, fast_out, n, reps);
            }
            if (f) check(slow_out == fast_out, "scalar/AVX2 output mismatch");
            std::cout << "kernel,points,repeats,median_seconds,mpoints_per_second,logical_gb_per_second,checksum\n";
            report("scalar", slow, n, reps, checksum(slow_out));
            if (f) report("avx2", fast, n, reps, checksum(fast_out));
            else std::cerr << "AVX2 unavailable; scalar fallback selected.\n";
            return 0;
        }
        std::cerr << "Usage: rigid-cloud test | bench POINTS REPEATS\n";
        return 2;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
