#include <iostream>
#include <cassert>
#include <cmath>

#include "modeling/md_to_rt_transform.h"
#include "math/TRS_transform.h"
#include "math/point3.h"

// Regression test for the modeler -> ray tracer transform conversion.
// For every local point q of a unit shape:
//     P * (M_md * q)  ==  M_rt * q
// where M_md is what the modeler draws (Mat4f::TRS), P is the world remap
// (x, y, z) -> (x, z, -y) used for camera/lights, and M_rt is what the ray tracer builds
// from the serialized translate/rotate/scale values. Points (not vectors) are used so the
// translation is checked too. Includes multi-axis rotations and gimbal-lock cases.

int main() {
    std::cout << "======== MD -> RT TRANSFORM TEST ========\n";

    const float rots[][3] = {
        {0, 0, 0}, {0.5f, 0, 0}, {0, 0.7f, 0}, {0, 0, 1.1f},
        {0.4f, 0.6f, 0}, {0.3f, 0.5f, 0.9f}, {1.2f, -0.8f, 2.5f},
        {-2.0f, 1.0f, 0.1f}, {0.0f, float(M_PI / 2), 0.0f}, {0.3f, float(M_PI / 2), 0.2f},
        {0.0f, 0.0f, float(M_PI / 2)}, {float(M_PI / 2), 0.0f, 0.0f},
    };

    // Points on/around the unit shapes: bbox corners, axis end points, a few more
    const double pts[][3] = {
        {1,1,1}, {-1,1,1}, {1,-1,1}, {1,1,-1}, {-1,-1,-1},
        {0,1,0}, {0,-1,0}, {1,0,0}, {0,0,1}, {0.3,-0.7,0.2},
    };

    double worst = 0.0;
    for (const auto& r : rots) {
        TRSDataf md;
        md.translation = Vec3f(1.5f, -2.0f, 0.7f);
        md.scale       = Vec3f(0.6f, 2.0f, 1.3f);
        md.rotation    = Vec3f(r[0], r[1], r[2]);

        // modeler matrix, as drawn
        Mat4f M_md = Mat4f::TRS(md.translation, md.rotation, md.scale);

        // ray tracer matrix from the serialized values
        TRSDatad rt = mdToRtTransform(md);
        TRSTransformd tr;
        tr.setTranslation(rt.translation);
        tr.setRotation(rt.rotation);
        tr.setScale(rt.scale);
        const Mat4d& M_rt = tr.getMatrix();

        for (const auto& q : pts) {
            Point3f pm = M_md * Point3f(float(q[0]), float(q[1]), float(q[2]));
            // P * p_md
            const double ex = pm.x, ey = pm.z, ez = -pm.y;
            Point3d got = M_rt * Point3d(q[0], q[1], q[2]);
            const double dx = ex - got.x, dy = ey - got.y, dz = ez - got.z;
            worst = std::max(worst, std::sqrt(dx * dx + dy * dy + dz * dz));
        }
    }

    std::cout << "max deviation (world units): " << worst << "\n";
    assert(worst < 1e-3);   // float precision in the modeler matrices

    std::cout << "MD -> RT transform test passed\n";
    return 0;
}
