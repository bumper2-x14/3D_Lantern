#ifndef COORD_COVERT_H
#define COORD_COVERT_H

#include "math/vec3.h"
#include "math/mat4.h"

/// @brief Single canonical MD -> RT coordinate conversion.
///        point() and linear() must always represent the same transform.
///        Currently identity while isolating the RT_Camera double-conversion bug.
struct MDtoRT {
    static Vec3f point(const Vec3f& v) {
        return v;
    }
    static Mat4f linear() {
        return Mat4f();
    }
};

#endif