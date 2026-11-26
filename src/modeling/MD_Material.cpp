#include "MD_Material.h"
#include "assets/perlin_texture.h"

MD_Material::MD_Material(const std::string& _name, Texture* t)
    : name(_name) ,type(MatType::TEXTURE), texture(t) {
    uploadTexture();
    uploadPerlinTables();
}

MD_Material::MD_Material(const std::string& _name, const Vec3f& _color, MatType _type, float _shininess)
    : name(_name), type(_type), color(_color), shininess(_shininess) {
    if (type == MatType::TEXTURE) type = MatType::DIFFUSE; // guard against misuse
}


MD_Material::~MD_Material() {
    if (gl_texture_id) glDeleteTextures(1, &gl_texture_id);
    if (perlin_grad_id) glDeleteTextures(1, &perlin_grad_id);
    if (perlin_perm_id) glDeleteTextures(1, &perlin_perm_id);
}

void MD_Material::uploadPerlinTables() {
    const auto* perlin = dynamic_cast<const PerlinTexture*>(texture);
    if (!perlin) return;

    switch (perlin->getType()) {
        case PerlinClassType::NOISE:
        case PerlinClassType::TURBULENCE:
        case PerlinClassType::MARBLE:
        case PerlinClassType::WOOD:
        case PerlinClassType::WARPED:
            break;
        default:
            return;   // other styles keep using the baked 2D texture
    }

    constexpr int N = Perlin::tableSize();
    const Perlin& gen = perlin->getNoise();
    std::vector<float> grad(N * 3), perm(N * 3);
    for (int i = 0; i < N; ++i) {
        grad[i * 3 + 0] = float(gen.gradients()[i].x);
        grad[i * 3 + 1] = float(gen.gradients()[i].y);
        grad[i * 3 + 2] = float(gen.gradients()[i].z);
        perm[i * 3 + 0] = float(gen.permutationX()[i]);
        perm[i * 3 + 1] = float(gen.permutationY()[i]);
        perm[i * 3 + 2] = float(gen.permutationZ()[i]);
    }

    auto makeTable = [&](const std::vector<float>& data) {
        GLuint id = 0;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        // exact values are read with texelFetch: no filtering, no mipmaps
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB32F, N, 1, 0, GL_RGB, GL_FLOAT, data.data());
        glBindTexture(GL_TEXTURE_2D, 0);
        return id;
    };
    perlin_grad_id = makeTable(grad);
    perlin_perm_id = makeTable(perm);
    perlin_type  = static_cast<int>(perlin->getType());
    perlin_scale = float(perlin->getScale());
}

void MD_Material::uploadTexture() {
    if(!texture) return;

    std::vector<RGB> buffer = texture->createPixelBuffer(TEX_RESOLUTION, TEX_RESOLUTION);

    glGenTextures(1, &gl_texture_id);
    glBindTexture(GL_TEXTURE_2D, gl_texture_id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,     GL_MIRRORED_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,     GL_MIRRORED_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8,
                 TEX_RESOLUTION, TEX_RESOLUTION, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, buffer.data());

    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void MD_Material::bind(const MD_Shader& shader) const {
    shader.setInt("u_materialType", static_cast<int>(type));
    // -1 = not a Perlin texture (must be reset on every bind: uniforms persist between draws)
    shader.setInt("u_perlinType", (type == MatType::TEXTURE) ? perlin_type : -1);

    switch(type) {
        case MatType::TEXTURE:
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, gl_texture_id);
            shader.setInt("u_texture", 0);
            if (perlin_type >= 0) {
                shader.setFloat("u_perlinScale", perlin_scale);
                glActiveTexture(GL_TEXTURE1);
                glBindTexture(GL_TEXTURE_2D, perlin_grad_id);
                shader.setInt("u_perlinGrad", 1);
                glActiveTexture(GL_TEXTURE2);
                glBindTexture(GL_TEXTURE_2D, perlin_perm_id);
                shader.setInt("u_perlinPerm", 2);
                glActiveTexture(GL_TEXTURE0);
            }
            break;
        case MatType::AMBIENT:
        case MatType::DIFFUSE:
            shader.setVec3("u_color", toVec3<float>(color));
            break;
        case MatType::SPECULAR:
            shader.setVec3("u_color", toVec3<float>(color));
            shader.setFloat("u_shininess", shininess);
            break;
    }
}

void MD_Material::unbind() const {
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
}