#ifndef COORD_COVERT_H
#define COORD_COVERT_H

#include "math/vec3.h"
#include "math/mat4.h"

/// @brief Single canonical MD -> RT coordinate conversion.
///        point() and linear() must always represent the same transform.
///        Currently identity while isolating the RT_Camera double-conversion bug.
struct MDtoRT {
    static Vec3f point(const Vec3f& v) {
        return Vec3f(v.x, v.z, -v.y);
    }
    static Mat4f linear() {
        static const Mat4f B = [] {
            Mat4f m; // identity default
            m(0,0)=1; m(0,1)=0; m(0,2)=0;
            m(1,0)=0; m(1,1)=0; m(1,2)=1;
            m(2,0)=0; m(2,1)=-1; m(2,2)=0;
            return m;
        }();
        return B;
    }
};

#endif