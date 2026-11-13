#include <iostream>
#include <cassert>
#include <cmath>

#include "math/TRS_transform.h"

// Regression test: the matrix the ray tracer uses to bring rays into object space
// (getInverse) must be the true inverse of the matrix used for bounding boxes and hit
// points (getMatrix), for ANY rotation, including rotations about 2+ axes.

static double maxDeviationFromIdentity(const Mat4d& a, const Mat4d& b) {
    Mat4d p = a * b;
    double e = 0.0;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            e = std::max(e, std::abs(p(i, j) - (i == j ? 1.0 : 0.0)));
    return e;
}

int main() {
    std::cout << "======== TRS TRANSFORM REGRESSION TEST ========\n";

    const double rots[][3] = {
        {0, 0, 0}, {45, 0, 0}, {0, 45, 0}, {0, 0, 45},
        {30, 40, 0}, {0, 40, 50}, {30, 0, 50}, {30, 40, 50},
        {90, 45, 30}, {120, 60, 150}, {-70, 200, 15}, {10, 80, 10},
    };

    for (const auto& r : rots) {
        TRSTransformd t;
        t.setTranslation({1.0, -2.0, 3.0});
        t.setScale({2.0, 0.5, 1.5});
        t.setRotation({r[0], r[1], r[2]});

        assert(maxDeviationFromIdentity(t.getMatrix(), t.getInverse())   < 1e-9);
        assert(maxDeviationFromIdentity(t.getMatrix(), t.buildInverse()) < 1e-9);
    }
    std::cout << "M * M^-1 == I for single and multi-axis rotations\n";

    // Forward order must be Rz * Ry * Rx (same convention as the modeler's Mat4::TRS)
    {
        const double deg = 35.0, rad = deg * M_PI / 180.0;
        TRSTransformd t;
        t.setRotation({deg, 2 * deg, -deg});
        Mat4d expected = Mat4d::rotationZ(-rad) * Mat4d::rotationY(2 * rad) * Mat4d::rotationX(rad);
        const Mat4d& got = t.getMatrix();
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                assert(std::abs(got(i, j) - expected(i, j)) < 1e-12);
    }
    std::cout << "Rotation order is Rz * Ry * Rx\n";

    std::cout << "All TRS transform tests passed\n";
    return 0;
}
