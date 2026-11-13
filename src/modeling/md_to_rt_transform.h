#ifndef MD_TO_RT_TRANSFORM_H
#define MD_TO_RT_TRANSFORM_H

#include <algorithm>
#include <cmath>

#include "math/mat4.h"
#include "math/TRS_data.h"
#include "math/vec3.h"

/// @brief Converts a modeler object transform into the transform the ray tracer expects.
///
/// The serializer maps the modeler world into the ray tracer world with the rigid
/// rotation P:  (x, y, z) -> (x, z, -y)  (used for the camera and lights too).
/// For an object with modeler matrix M_md = T * R * S, the ray tracer matrix must be
///
///     M_rt = P * M_md = T(P t) * (P * R) * S
///
/// because the unit shapes (cylinder/cone along local Y, etc.) are defined the same way
/// in both programs. So the translation is remapped, the scale is kept as is, and the
/// rotation is the matrix product P * R, converted back to Euler angles (degrees, order
/// Rz * Ry * Rx, matching TRSTransform). Remapping Euler angles component by component
/// (and swapping scale axes) is only valid for single-axis rotations and symmetric shapes.
///
/// The rotation matrix is built with the modeler's own Mat4::TRS, so the result matches
/// whatever the modeler draws, independently of the unit its rotation values are in.
inline TRSDatad mdToRtTransform(const TRSDataf& md) {
    // Pure rotation exactly as the modeler computes it
    const Mat4f R = Mat4f::TRS(Vec3f(0.f, 0.f, 0.f), md.rotation, Vec3f(1.f, 1.f, 1.f));

    // R_rt = P * R_md   with P = [[1,0,0],[0,0,1],[0,-1,0]]
    double m[3][3];
    for (int j = 0; j < 3; ++j) {
        m[0][j] =  double(R(0, j));
        m[1][j] =  double(R(2, j));
        m[2][j] = -double(R(1, j));
    }

    // Euler extraction for R = Rz(c) * Ry(b) * Rx(a)
    double a, b, c;
    b = std::asin(std::clamp(-m[2][0], -1.0, 1.0));
    if (std::abs(m[2][0]) < 0.999999) {
        a = std::atan2(m[2][1], m[2][2]);
        c = std::atan2(m[1][0], m[0][0]);
    } else {
        // gimbal lock: only a - c (or a + c) is defined, put it all in a
        c = 0.0;
        a = std::atan2(-m[1][2], m[1][1]);
    }
    const double rad2deg = 180.0 / M_PI;

    TRSDatad rt;
    rt.translation = Vec3d(double(md.translation.x),
                           double(md.translation.z),
                          -double(md.translation.y));
    rt.rotation    = Vec3d(a * rad2deg, b * rad2deg, c * rad2deg);
    rt.scale       = Vec3d(double(md.scale.x), double(md.scale.y), double(md.scale.z));
    return rt;
}

#endif
