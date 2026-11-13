#include <glad/glad.h>
#include "MD_Object.h"
#include "math/TRS_data.h"
#include "interpreter/coord_convert.h"

MD_Object::MD_Object(const std::string& _name, MD_Shape* _shape, MD_Material* _material, const TRSDataf& _trsData)
    : name(_name), shape(_shape), material(_material), trs(_trsData)
{}

Mat4f MD_Object::getTransformMatrix() const {
    return Mat4f::TRS(trs.translation, trs.rotation, trs.scale);
}

inline static Vec3f extractEulerXYZ_deg(const Mat4f& R) {
    float sb = std::clamp(R(0,2), -1.0f, 1.0f);
    float b  = std::asin(sb);
    float a, c;
    const float cb = std::cos(b);
    if (std::abs(cb) > 1e-6f) {
        a = std::atan2(-R(1,2), R(2,2));
        c = std::atan2(-R(0,1), R(0,0));
    } else {
        c = 0.0f;
        float sbSign = (sb >= 0.0f) ? 1.0f : -1.0f;
        a = std::atan2(sbSign * R(1,0), R(1,1));
    }
    constexpr float RAD2DEG = 180.0f / float(M_PI);
    return Vec3f(a * RAD2DEG, b * RAD2DEG, c * RAD2DEG);
}

std::string MD_Object::serialize() const {
    std::string mat_ref = material ? material->getName() : "default_mat";

    Vec3f rt_translation = MDtoRT::point(trs.translation);
    Vec3f rt_scale = trs.scale;

    static const Mat4f B = MDtoRT::linear();
    Mat4f R_md = Mat4f::rotationZ(trs.rotation.z)
               * Mat4f::rotationY(trs.rotation.y)
               * Mat4f::rotationX(trs.rotation.x);
    Mat4f R_rt = B * R_md * B.transpose();
    Vec3f rt_rotation = extractEulerXYZ_deg(R_rt); // radians — confirm RT parser expects radians here

    std::string result = "object {\n";
    result += "    name "         + name + "\n";
    result += "    type "         + shape->typeToString(shape->type) + "\n";
    result += "    material_ref " + mat_ref + "\n";
    result += "    translate " + std::to_string(rt_translation.x) + " "
                                + std::to_string(rt_translation.y) + " "
                                + std::to_string(rt_translation.z) + "\n";
    result += "    rotate "    + std::to_string(rt_rotation.x) + " "
                                + std::to_string(rt_rotation.y) + " "
                                + std::to_string(rt_rotation.z) + "\n";
    result += "    scale "     + std::to_string(rt_scale.x) + " "
                                + std::to_string(rt_scale.y) + " "
                                + std::to_string(rt_scale.z) + "\n";
    result += "}\n";
    return result;
}

void MD_Object::draw(MD_Shader& shader) {
    if (!shape) return;

    const MD_Mesh* mesh = shape->getMesh();
    glBindVertexArray(mesh->VAO);

    // MATERIAL BIND
    if (material) {
        material->bind(shader);
    }

    // DRAW
    glDrawElements(GL_TRIANGLES,
                   (GLsizei)mesh->data->indices.size(),
                   GL_UNSIGNED_INT, 0);

    // MATERIAL UNBIND
    if (material) {
        material->unbind();
    }

    glBindVertexArray(0);
}

