#include "rigid.hpp"

void rigid::scalar(ReadCloud in, WriteCloud out, std::size_t n, const Transform& t) {
    float* dst[3] = {out.x, out.y, out.z};
    for (std::size_t i = 0; i < n; ++i) {
        const float x = in.x[i], y = in.y[i], z = in.z[i];
        for (unsigned r = 0; r < 3; ++r) {
            const auto& m = t.row[r];
            dst[r][i] = (((m[0] * x) + (m[1] * y)) + (m[2] * z)) + m[3];
        }
    }
}
