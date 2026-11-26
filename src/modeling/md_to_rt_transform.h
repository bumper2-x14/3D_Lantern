#ifndef MD_TO_RT_TRANSFORM_H
#define MD_TO_RT_TRANSFORM_H

#include <algorithm>
#include <cmath>

#include "math/mat4.h"
#include "math/TRS_data.h"
#include "math/vec3.h"
#include "modeling/MD_Shape.h"

/// @brief Converts a modeler object transform into the transform the ray tracer expects.
///
/// WORLD AXES: the modeler and the ray tracer are both right-handed and Y-up (the modeler
/// camera has up = +Y and looks down -Z, the ray tracer is the same). So camera, lights
/// and object positions are NOT remapped: translation passes through unchanged.
///
/// SHAPES: the unit shapes are not built identically in the two programs, so each shape
/// needs a small local correction L (ray tracer local space -> modeler local space), and
/// the ray tracer matrix is  M_rt = M_md * L.  Differences found in the sources:
///
///   sphere, cylinder, disk  identical (radius 1, axis +Y, cylinder y in [-1, 1])
///   box                     modeler is +-0.5 (size 1), ray tracer is +-1      -> L = 0.5 * I
///   quad                    modeler 5x5 in the XZ plane (normal +Y),
///                           ray tracer 1x1 in the XY plane (normal +Z)        -> L = 5 * P
///                           with P: (x, y, z) -> (x, z, -y)
///   cone                    modeler base at y=0, apex at y=1; ray tracer apex
///                           at y=0, base at y=-1                              -> L = T(0, 1, 0)
///   torus                   same axis and major radius (tube radius 0.3 vs 0.25: left as is)
///
/// Rotation is returned as Euler angles in DEGREES, order Rz * Ry * Rx (what TRSTransform
/// builds). The rotation is derived from the modeler's own matrix (Mat4f::TRS), so it is
/// correct whatever unit the modeler stores its angles in.
inline TRSDatad mdToRtTransform(const TRSDataf& md, ShapeType type = ShapeType::SPHERE) {
    // Pure rotation exactly as the modeler computes it (3x3 block)
    const Mat4f Rm = Mat4f::TRS(Vec3f(0.f, 0.f, 0.f), md.rotation, Vec3f(1.f, 1.f, 1.f));
    double R[3][3];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            R[i][j] = double(Rm(i, j));

    double t[3] = { double(md.translation.x), double(md.translation.y), double(md.translation.z) };
    double s[3] = { double(md.scale.x),       double(md.scale.y),       double(md.scale.z)       };

    switch (type) {
        case ShapeType::BOX:
            for (double& v : s) v *= 0.5;
            break;

        case ShapeType::QUAD: {
            // R_rt = R * P   (P rows: (1,0,0), (0,0,1), (0,-1,0))
            double out[3][3];
            for (int i = 0; i < 3; ++i) {
                out[i][0] =  R[i][0];
                out[i][1] = -R[i][2];
                out[i][2] =  R[i][1];
            }
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    R[i][j] = out[i][j];
            // S * P = P * S' with S' = diag(sx, sz, sy); then the 5x size factor
            const double sy = s[1], sz = s[2];
            s[1] = 5.0 * sz;
            s[2] = 5.0 * sy;
            s[0] *= 5.0;
            break;
        }

        case ShapeType::CONE:
            // M_md * T(0,1,0) = T(t + R * (0, sy, 0)) * R * S
            for (int i = 0; i < 3; ++i)
                t[i] += R[i][1] * s[1];
            break;

        default:
            break;
    }

    // Euler extraction for R = Rz(c) * Ry(b) * Rx(a)
    double a, b, c;
    b = std::asin(std::clamp(-R[2][0], -1.0, 1.0));
    if (std::abs(R[2][0]) < 0.999999) {
        a = std::atan2(R[2][1], R[2][2]);
        c = std::atan2(R[1][0], R[0][0]);
    } else {
        // gimbal lock: only a - c (or a + c) is defined, put it all in a
        c = 0.0;
        a = std::atan2(-R[1][2], R[1][1]);
    }
    const double rad2deg = 180.0 / M_PI;

    TRSDatad rt;
    rt.translation = Vec3d(t[0], t[1], t[2]);
    rt.rotation    = Vec3d(a * rad2deg, b * rad2deg, c * rad2deg);
    rt.scale       = Vec3d(s[0], s[1], s[2]);
    return rt;
}

#endif
