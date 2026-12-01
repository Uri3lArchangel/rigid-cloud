#pragma once

#include <cstddef>

namespace rigid {
struct ReadCloud { const float *x, *y, *z; };
struct WriteCloud { float *x, *y, *z; };
struct Transform { float row[3][4]; };
using Kernel = void (*)(ReadCloud, WriteCloud, std::size_t, const Transform&);

// Buffers must each contain at least n floats. Use six disjoint ranges for
// out-of-place transforms, or pass three disjoint axes as both input and
// output (matching X, Y and Z) for an in-place transform. Other overlaps are
// not supported.
// Zero points allow null pointers. No particular SIMD alignment is required.
void scalar(ReadCloud in, WriteCloud out, std::size_t n, const Transform& t);
bool has_avx2() noexcept;
// A null result means AVX2 is unavailable on this architecture/compiler/host.
Kernel avx2() noexcept;
Kernel choose() noexcept;
}
