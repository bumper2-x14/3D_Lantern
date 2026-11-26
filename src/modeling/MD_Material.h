#ifndef MD_MATERIAL_H
#define MD_MATERIAL_H

#include "MD_Shader.h"
#include "assets/texture.h"
#include "math/vec3.h"

/// @brief Represents a material used for rendering (color or texture + lighting info).
class MD_Material{
    public:
        static constexpr int TEX_RESOLUTION = 256; ///< Default resolution used for generated textures.

        /// @brief Different types of material behavior.
        enum class MatType {
            TEXTURE,  ///< Uses a texture.
            AMBIENT,  ///< Ambient-only color.
            DIFFUSE,  ///< Diffuse lighting.
            SPECULAR  ///< Specular lighting (with shininess).
        };

        /// @brief Creates a material using a texture.
        /// @param _texture Pointer to the texture.
        MD_Material(const std::string& _name ,Texture* _texture);

        /// @brief Creates a material using a flat color.
        /// @param color Base color.
        /// @param type Type of material (ambient, diffuse, specular).
        /// @param shininess Specular exponent (used for lighting).
        MD_Material(const std::string& _name, const Vec3f& color, MatType type, float shininess = 32.f);

        /// @brief Destructor (frees GL resources if needed).
        ~MD_Material();

        // disable copy (material owns GPU resources)
        MD_Material(const MD_Material&) = delete;
        MD_Material& operator=(const MD_Material&) = delete;

        /// @brief Sends material data to the shader (texture or color + lighting).
        /// @param shader Shader used for rendering.
        void bind(const MD_Shader& shader) const;

        /// @brief Unbinds the material (cleanup state if needed).
        void unbind() const;

        /// @brief Returns the material type.
        MatType getType() const { return type; }

        /// @brief Returns the material name.
        std::string getName() const { return name; }

        /// @brief Checks if this material uses a texture.
        bool hasTexture() const { return type == MatType::TEXTURE; }

        /// @brief Returns the base color.
        Color getColor() const { return color; }

        /// @brief Returns the shininess value.
        float getShininess() const { return shininess; }

        /// @brief Returns the texture pointer.
        Texture* getTexture() const { return texture; }

        /// @brief Returns the OpenGL texture id.
        unsigned int getTextureId(){ return gl_texture_id; }

        /// @brief Updates the material color.
        void setColor(const Color& _color) { color = _color; }

        /// @brief Updates the specular shininess.
        void setShininess(float s) { shininess = s; }

    private:
        /// @brief Uploads the texture to the GPU.
        void uploadTexture();

        /// @brief If the texture is a supported Perlin type, uploads its noise tables so the
        ///        shader can evaluate the same 3D pattern as the ray tracer.
        void uploadPerlinTables();

        std::string name;
        MatType type = MatType::DIFFUSE; ///< Type of material.
        Texture* texture = nullptr; ///< Pointer to texture (if any).
        Color color {}; ///< Base color.
        float shininess = 32.f; ///< Specular intensity.
        unsigned int gl_texture_id = 0; ///< OpenGL texture ID.

        int perlin_type = -1;            ///< PerlinClassType value, or -1 if not a supported Perlin texture.
        float perlin_scale = 1.f;        ///< Pattern scale of the Perlin texture.
        unsigned int perlin_grad_id = 0; ///< 256x1 RGB32F texture: gradient vectors.
        unsigned int perlin_perm_id = 0; ///< 256x1 RGB32F texture: x/y/z permutation tables.
};

#endif