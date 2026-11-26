#include <algorithm>
#include <iostream>
#include <cassert>
#include <cmath>
#include <vector>
#include <glad/glad.h>
#include <SDL2/SDL.h>

#include "modeling/MD_Shader.h"
#include "modeling/MD_Material.h"
#include "modeling/MD_Object.h"
#include "modeling/MD_Quad.h"
#include "assets/perlin_texture.h"
#include "math/mat4.h"

// The modeler preview must show the same Perlin pattern as the ray tracer.
// This renders a tilted quad with the real trs_shader and MD_Material into an offscreen
// buffer and compares sampled pixels with PerlinTexture::sample (what the ray tracer
// evaluates) at the exact world point seen by each pixel.

static const int W = 128, H = 128;

int main() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return -1;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_Window* window = SDL_CreateWindow("t", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window) return -1;
    SDL_GLContext ctx = SDL_GL_CreateContext(window);
    if (!ctx || !gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) return -1;

    std::cout << "======== MD PERLIN SHADER TEST ========\n";

    MD_Shader shader(SHADER_DIR "trs_shader.vs", SHADER_DIR "trs_shader.fs");

    // offscreen target
    GLuint fbo = 0, color_tex = 0;
    glGenTextures(1, &color_tex);
    glBindTexture(GL_TEXTURE_2D, color_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color_tex, 0);
    assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
    glViewport(0, 0, W, H);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    // camera
    const Vec3f eye(0.5f, 4.0f, 5.0f), target(0.f, 0.f, 0.f), up(0.f, 1.f, 0.f);
    const float fovY = 0.7f;                      // radians
    const float aspect = float(W) / float(H);
    Mat4f view = Mat4f::lookAt(eye, target, up);
    Mat4f proj = Mat4f::perspective(fovY, aspect, 0.1f, 200.f);

    // tilted quad (modeler quad: 5x5 in the XZ plane), big enough to fill the view
    MD_Quad quad(5.f, 5.f);
    TRSDataf trs;
    trs.translation = Vec3f(0.3f, -0.4f, 0.2f);
    trs.scale       = Vec3f(10.f, 1.f, 10.f);
    trs.rotation    = Vec3f(0.4f, 0.5f, 0.2f);
    Mat4f model = Mat4f::TRS(trs.translation, trs.rotation, trs.scale);

    // plane through the quad: point T and normal n (from the model matrix, in world space)
    auto toV = [](const Vec3f& v) { return Vec3d(v.x, v.y, v.z); };
    Vec3f t0 = Vec3f(model * Point3f(0.f, 0.f, 0.f));
    Vec3f tx = Vec3f(model * Point3f(1.f, 0.f, 0.f));
    Vec3f tz = Vec3f(model * Point3f(0.f, 0.f, 1.f));
    Vec3d T = toV(t0);
    Vec3d n = normalize(cross(toV(tx) - T, toV(tz) - T));

    // camera basis exactly as lookAt builds it
    Vec3d e = toV(eye);
    Vec3d f = normalize(toV(target) - e);
    Vec3d r = normalize(cross(f, toV(up)));
    Vec3d u = cross(r, f);
    const double tanHalf = std::tan(double(fovY) * 0.5);

    auto drawAndRead = [&](MD_Material& mat, std::vector<unsigned char>& pixels) {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT);
        shader.apply();
        shader.setMat4("uProjection", proj);
        shader.setMat4("uLocalToView", view * model);
        shader.setMat4("uLocalToWorld", model);
        shader.setVec3("u_viewPos", Vec3f(0.f, 0.f, 0.f));
        shader.setFloat("uAmbient", 0.f);
        shader.setInt("uNbLights", 0);     // no lights: output color == base color
        shader.setBool("uSelected", false);
        shader.setVec3("uSelectionTint", Vec3f(0.f, 0.f, 0.f));
        MD_Object obj("q", &quad, &mat, trs);
        obj.draw(shader);
        pixels.assign(W * H * 4, 0);
        glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    };

    struct Case { const char* name; PerlinClassType type; double scale; };
    const Case cases[] = {
        { "noise",      PerlinClassType::NOISE,      3.0 },
        { "turbulence", PerlinClassType::TURBULENCE, 2.0 },
        { "marble",     PerlinClassType::MARBLE,     4.0 },
        { "wood",       PerlinClassType::WOOD,       1.5 },
        { "warped",     PerlinClassType::WARPED,     2.5 },
    };

    std::vector<unsigned char> pixels;
    for (const Case& c : cases) {
        PerlinTexture tex(c.type, c.scale);
        MD_Material mat(std::string("m_") + c.name, &tex);
        drawAndRead(mat, pixels);

        int worst = 0; double sum = 0; int count = 0;
        for (int py = 4; py < H; py += 7) {
            for (int px = 4; px < W; px += 7) {
                // world point seen by this pixel center
                const double nx = (px + 0.5) / W * 2.0 - 1.0;
                const double ny = (py + 0.5) / H * 2.0 - 1.0;
                Vec3d dir = r * (nx * aspect * tanHalf) + u * (ny * tanHalf) + f;
                const double s = dot(n, T - e) / dot(n, dir);
                Vec3d pw = e + dir * s;

                Color expect = tex.sample(Vec2d(0, 0), Point3d(pw.x, pw.y, pw.z));
                RGB er = expect.toRGB();
                const unsigned char* got = &pixels[(py * W + px) * 4];
                worst = std::max({ worst, std::abs(int(got[0]) - int(er.r)),
                                          std::abs(int(got[1]) - int(er.g)),
                                          std::abs(int(got[2]) - int(er.b)) });
                sum += std::abs(int(got[0]) - int(er.r)) + std::abs(int(got[1]) - int(er.g))
                     + std::abs(int(got[2]) - int(er.b));
                ++count;
                if (count <= 3 || (px == 60 && py == 60))
                    std::cerr << "  px(" << px << "," << py << ") got "
                              << int(got[0]) << "," << int(got[1]) << "," << int(got[2])
                              << " expect " << int(er.r) << "," << int(er.g) << "," << int(er.b)
                              << "  world " << pw.x << "," << pw.y << "," << pw.z << std::endl;
            }
        }
        const double mean = sum / (3.0 * count);
        std::cerr << c.name << ": max diff " << worst << "/255, mean " << mean << std::endl;
        assert(worst <= 6);
        assert(mean < 1.0);
    }

    // A plain colored material drawn after a Perlin one must not inherit Perlin mode.
    {
        MD_Material flat("flat", Vec3f(0.2f, 0.4f, 0.6f), MD_Material::MatType::DIFFUSE);
        drawAndRead(flat, pixels);
        const unsigned char* got = &pixels[((H / 2) * W + W / 2) * 4];
        assert(std::abs(int(got[0]) - 51)  <= 1);   // 0.2 * 255
        assert(std::abs(int(got[1]) - 102) <= 1);   // 0.4 * 255
        assert(std::abs(int(got[2]) - 153) <= 1);   // 0.6 * 255
        std::cout << "flat material after Perlin: ok\n";
    }

    std::cout << "MD Perlin shader test passed\n";
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &color_tex);
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(window);
    return 0;
}
