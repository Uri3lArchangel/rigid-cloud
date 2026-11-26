#include "rigid.hpp"

#if !defined(RIGID_SCALAR_ONLY) && (defined(__GNUC__) || defined(__clang__)) && (defined(__x86_64__) || defined(__i386__))
#include <immintrin.h>

namespace {
static_assert(sizeof(float) == 4, "SIMD kernel expects 32-bit float");
__attribute__((target("avx2")))
void avx2_impl(rigid::ReadCloud in, rigid::WriteCloud out, std::size_t n,
               const rigid::Transform& t) {
    __m256 coeff[3][4];
    for (unsigned r = 0; r < 3; ++r)
        for (unsigned c = 0; c < 4; ++c)
            coeff[r][c] = _mm256_set1_ps(t.row[r][c]);

    const std::size_t vector_end = n - (n % 8);
    std::size_t i = 0;
    float* dst[3] = {out.x, out.y, out.z};
    for (; i < vector_end; i += 8) {
        const __m256 x = _mm256_loadu_ps(in.x + i);
        const __m256 y = _mm256_loadu_ps(in.y + i);
        const __m256 z = _mm256_loadu_ps(in.z + i);
        for (unsigned r = 0; r < 3; ++r) {
            const __m256 xy = _mm256_add_ps(_mm256_mul_ps(coeff[r][0], x),
                                           _mm256_mul_ps(coeff[r][1], y));
            const __m256 xyz = _mm256_add_ps(xy, _mm256_mul_ps(coeff[r][2], z));
            _mm256_storeu_ps(dst[r] + i, _mm256_add_ps(xyz, coeff[r][3]));
        }
    }
    if (i != n)
        rigid::scalar({in.x + i, in.y + i, in.z + i}, {out.x + i, out.y + i, out.z + i},
                      n - i, t);
}
}
bool rigid::has_avx2() noexcept { return __builtin_cpu_supports("avx2"); }
rigid::Kernel rigid::avx2() noexcept { return has_avx2() ? &avx2_impl : nullptr; }
#else
bool rigid::has_avx2() noexcept { return false; }
rigid::Kernel rigid::avx2() noexcept { return nullptr; }
#endif

rigid::Kernel rigid::choose() noexcept {
    const auto fast = avx2();
    return fast ? fast : &scalar;
}
