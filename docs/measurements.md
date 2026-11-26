# Reproducible measurements

Observed in one Linux x86-64 VM, AMD EPYC 9V74, GNU C++ 14.2.0 (Debian). Default `-O3`, C++17, floating-point contraction disabled. Neither process pinning nor hardware counters was used. The results below are indicative and may change with CPU scheduling, cache state, compiler or workload.

```sh
make test
make bench
make BUILD=build-auto SCALAR_FLAGS= all
build-auto/rigid-cloud bench 1048576 20
```

The first command runs the correctness suite and benchmark smoke test. Each measurement uses deterministic pseudorandom SoA inputs, two timed-kernel warmup calls (excluded from results), and seven wall-clock samples per implementation. Measurement order alternates by trial. Each sample repeatedly transforms the same arrays. It excludes allocation, random generation, output checking and checksum calculation. The reported time is the median of seven and includes call overhead. Larger data may still fit in shared CPU cache, so this is not a cold-memory benchmark.

Raw data from the default build:

```csv
kernel,points,repeats,median_seconds,mpoints_per_second,logical_gb_per_second,checksum
scalar,4096,1000,0.011921372,343.584614,8.24603074,13858.7743
avx2,4096,1000,0.001782238,2298.23402,55.1576164,13858.7743
scalar,1048576,20,0.052548314,399.090254,9.5781661,8043541.85
avx2,1048576,20,0.012610327,1663.04331,39.9130395,8043541.85
```

Separate build with auto-vectorization allowed for the baseline. The CSV label remains `scalar` because it identifies the source kernel, not instructions emitted by the compiler.

```csv
kernel,points,repeats,median_seconds,mpoints_per_second,logical_gb_per_second,checksum
scalar,1048576,20,0.04743958,442.067995,10.6096319,8043541.85
avx2,1048576,20,0.012611099,1662.94151,39.9105962,8043541.85
```

Assembly check:

```sh
objdump -d -C build/rigid-cloud | grep -E 'vmovups|vmulps|vaddps'
```

The local build included YMM-width loads, float vector multiplication and addition in the dispatched kernel. The main translation unit has no AVX2 compile target. An explicit scalar-only build also passed the tests and selected the scalar path; this was not a physical non-AVX2 machine. AddressSanitizer and UndefinedBehaviorSanitizer checks passed with leak detection disabled because the sandbox is incompatible with LeakSanitizer:

```sh
ASAN_OPTIONS=detect_leaks=0 make BUILD=build-san \
  CXXFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie' test
```

No GPU timings, memory-controller measurements, or production performance claims.
