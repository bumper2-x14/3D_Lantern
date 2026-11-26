#include <iostream>
#include <cassert>
#include <cmath>
#include <glad/glad.h>
#include <SDL2/SDL.h>

#include "modeling/md_to_rt_transform.h"
#include "modeling/MD_Box.h"
#include "modeling/MD_Quad.h"
#include "modeling/MD_Cone.h"
#include "modeling/MD_Cylinder.h"
#include "math/TRS_transform.h"
#include "math/point3.h"

// Regression test for the modeler -> ray tracer transform conversion.
//
// Part 1 checks, on the modeler's real meshes, the shape facts that mdToRtTransform relies
// on (box size, quad plane and size, cone base/apex, cylinder extent).
// Part 2 checks that for every shape and for rotations about several axes, the ray tracer
// matrix built from the serialized values places each ray tracer local point where the
// modeler draws the corresponding modeler local point:
//     M_md * L(q)  ==  M_rt * q
// with the per-shape local correction L documented in md_to_rt_transform.h.

static const float EPS = 1e-4f;

struct Extent { float lo[3] = { 1e9f, 1e9f, 1e9f }; float hi[3] = { -1e9f, -1e9f, -1e9f }; };

static Extent extentOf(MD_Shape& shape) {
    Extent e;
    for (const auto& v : shape.getMesh()->data->vertices) {
        const float p[3] = { v.position.x, v.position.y, v.position.z };
        for (int i = 0; i < 3; ++i) { e.lo[i] = std::min(e.lo[i], p[i]); e.hi[i] = std::max(e.hi[i], p[i]); }
    }
    return e;
}

static bool near(float a, float b) { return std::abs(a - b) < EPS; }

// RT local point -> MD local point, per shape (see md_to_rt_transform.h)
static Point3d localCorrection(ShapeType t, const Point3d& q) {
    switch (t) {
        case ShapeType::BOX:  return Point3d(0.5 * q.x, 0.5 * q.y, 0.5 * q.z);
        case ShapeType::QUAD: return Point3d(5.0 * q.x, 5.0 * q.z, -5.0 * q.y);
        case ShapeType::CONE: return Point3d(q.x, q.y + 1.0, q.z);
        default:              return q;
    }
}

int main() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return -1;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_Window* window = SDL_CreateWindow("t", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window) return -1;
    SDL_GLContext ctx = SDL_GL_CreateContext(window);
    if (!ctx || !gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) return -1;

    std::cout << "======== MD -> RT TRANSFORM TEST ========\n";

    // ---- Part 1: shape facts on the real modeler meshes ----
    {
        MD_Box box(1.0f);
        Extent e = extentOf(box);
        for (int i = 0; i < 3; ++i) { assert(near(e.lo[i], -0.5f)); assert(near(e.hi[i], 0.5f)); }

        MD_Quad quad(5.0f, 5.0f);
        e = extentOf(quad);
        assert(near(e.lo[0], -2.5f) && near(e.hi[0], 2.5f));   // x
        assert(near(e.lo[1], 0.f)   && near(e.hi[1], 0.f));    // flat in XZ (normal +Y)
        assert(near(e.lo[2], -2.5f) && near(e.hi[2], 2.5f));   // z

        MD_Cone cone(25);
        e = extentOf(cone);
        assert(near(e.lo[1], 0.f) && near(e.hi[1], 1.f));      // base y=0, apex y=1
        // base radius 1 (odd segment count: no vertex exactly at x = -1, nearest is ~ -0.99)
        assert(near(e.hi[0], 1.f) && e.lo[0] < -0.98f && e.lo[0] >= -1.f - EPS);

        MD_Cylinder cyl(25);
        e = extentOf(cyl);
        assert(near(e.lo[1], -1.f) && near(e.hi[1], 1.f));     // y in [-1, 1]
        assert(near(e.hi[0], 1.f));                            // radius 1
    }
    std::cout << "modeler shape facts verified\n";

    // ---- Part 2: placement of every shape under single/multi-axis rotations ----
    const float rots[][3] = {
        {0, 0, 0}, {0.5f, 0, 0}, {0, 0.7f, 0}, {0, 0, 1.1f},
        {0.4f, 0.6f, 0}, {0.3f, 0.5f, 0.9f}, {1.2f, -0.8f, 2.5f},
        {-2.0f, 1.0f, 0.1f}, {0.0f, float(M_PI / 2), 0.0f}, {0.3f, float(M_PI / 2), 0.2f},
        {0.0f, 0.0f, float(M_PI / 2)}, {float(M_PI / 2), 0.0f, 0.0f},
    };
    const ShapeType types[] = { ShapeType::BOX, ShapeType::SPHERE, ShapeType::CYLINDER,
                                ShapeType::CONE, ShapeType::DISK, ShapeType::QUAD, ShapeType::TORUS };
    const double pts[][3] = {
        {1,1,1}, {-1,1,1}, {1,-1,1}, {1,1,-1}, {-1,-1,-1},
        {0,1,0}, {0,-1,0}, {1,0,0}, {0,0,1}, {0.3,-0.7,0.2}, {0,0,0},
    };

    double worst = 0.0;
    for (ShapeType type : types) {
        for (const auto& r : rots) {
            TRSDataf md;
            md.translation = Vec3f(1.5f, -2.0f, 0.7f);
            md.scale       = Vec3f(0.6f, 2.0f, 1.3f);
            md.rotation    = Vec3f(r[0], r[1], r[2]);

            Mat4f M_md = Mat4f::TRS(md.translation, md.rotation, md.scale);

            TRSDatad rt = mdToRtTransform(md, type);
            TRSTransformd tr;
            tr.setTranslation(rt.translation);
            tr.setRotation(rt.rotation);
            tr.setScale(rt.scale);
            const Mat4d& M_rt = tr.getMatrix();

            for (const auto& q : pts) {
                Point3d qr(q[0], q[1], q[2]);
                Point3d lq = localCorrection(type, qr);
                Point3f pm = M_md * Point3f(float(lq.x), float(lq.y), float(lq.z));
                Point3d got = M_rt * qr;
                const double dx = pm.x - got.x, dy = pm.y - got.y, dz = pm.z - got.z;
                worst = std::max(worst, std::sqrt(dx * dx + dy * dy + dz * dz));
            }
        }
    }
    std::cout << "max deviation (world units): " << worst << "\n";
    assert(worst < 2e-3);   // float precision in the modeler matrices

    // The world is Y-up in both programs: a pure translation must pass through unchanged.
    {
        TRSDataf md;
        md.translation = Vec3f(1.f, 2.f, 3.f);
        md.scale = Vec3f(1.f, 1.f, 1.f);
        md.rotation = Vec3f(0.f, 0.f, 0.f);
        TRSDatad rt = mdToRtTransform(md, ShapeType::SPHERE);
        assert(near(float(rt.translation.x), 1.f) && near(float(rt.translation.y), 2.f)
               && near(float(rt.translation.z), 3.f));
    }

    std::cout << "MD -> RT transform test passed\n";
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(window);
    return 0;
}
