# Rigid Cloud

A CPU benchmark and reference implementation for applying one rigid transform to a batch of 3D points. The kernel computes `p' = R p + t` and provides a portable C++17 reference and a runtime-dispatched 256-bit SIMD implementation. The workload is relevant to robotics, point-cloud preprocessing, and game-engine geometry tools.

| Workload | Scalar reference | SIMD | Ratio |
| --- | ---: | ---: | ---: |
| 4,096 points × 1,000 calls | 344 Mpoint/s | 2,298 Mpoint/s | 6.69× |
| 1,048,576 points × 20 calls | 399 Mpoint/s | 1,663 Mpoint/s | 4.17× |

Measured single-threaded in one AMD EPYC 9V74 guest with GCC 14.2. Compare against a reference with auto-vectorization intentionally disabled. With those compiler flags removed in a separate run, the 1M-point ratio was **3.76×**, not 4.17×. These are local measurements, not throughput guarantees. See [raw numbers and methodology](docs/measurements.md).

## Run it

Requires Make and GCC or Clang. No third-party libraries.

```sh
make test
make bench
build/rigid-cloud bench 1000003 20
make BUILD=build-scalar CPPFLAGS=-DRIGID_SCALAR_ONLY test
```

The benchmark writes CSV with median elapsed time, points per second, logical GB/s (12 bytes read + 12 bytes written per point), and a checksum. On an AVX2 host it compares the entire scalar and SIMD outputs, not just their checksums. Logical GB/s is **not** measured memory-bus traffic.

## Design

- **Structure of arrays:** separate X/Y/Z arrays allow each load to fetch eight adjacent scalars for one axis; no lane shuffles or gather loads. Input and output should be kept in this layout by callers to avoid conversion cost.
- **Runtime isolation:** only the SIMD implementation is compiled with an AVX2 target. The dispatcher uses the compiler CPU feature check; unsupported hosts get the scalar function. SIMD uses packed float operations and unaligned loads, and AVX2 is the dispatch floor for this build.
- **No padded arrays required:** the SIMD loop stops at the last full eight-point block, then calls the reference for the remaining points. Tests cover sizes 0, 1, 2, 7–9, 15–17, 31–33, 257 and 1009, eight offsets, output guards, exact 90° rotation and a double-precision reference for a dense transform.
- **Numerics:** no fast-math or FMA contraction in the default build. The test compares finite inputs to a tolerance, while identical-kernel-order results on the benchmark must compare equal. NaN/Inf and overflow behavior are not characterized.

Use disjoint input and output arrays, or reuse the same X, Y, and Z buffers
for an in-place transform to avoid a second point cloud allocation. The axes
must not overlap each other; shifted or cross-axis aliasing is unsupported.
Both SIMD and scalar kernels snapshot each point or vector block before writing,
and tests compare in-place output and guards with the out-of-place result. It does not validate that the caller's matrix is an orthonormal rotation, allocate buffers, parallelize, or include transfer/conversion costs. No CUDA path is included in this version.

## Attribution

Portfolio prototype. The local correctness checks and benchmarks are not evidence of production usage.
