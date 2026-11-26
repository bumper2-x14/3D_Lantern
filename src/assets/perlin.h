#ifndef PERLIN_H
#define PERLIN_H

#include <random>

#include "math/vec3.h"
#include "math/point3.h"

/// @brief Basic Perlin noise generator.
///        Used to create smooth procedural patterns.
class Perlin {
    public:
        /// @brief Constructor. The gradient vectors and permutation tables come from a
        ///        fixed-seed generator, so every Perlin instance (ray tracer, modeler
        ///        preview shader) has identical tables and produces the same pattern.
        Perlin();

        /// @brief Number of entries in each table.
        static constexpr int tableSize() { return cluster_count; }

        /// @brief Gradient vectors (tableSize() entries).
        const Vec3d* gradients() const { return rand_vec; }

        /// @brief Permutation tables for x, y and z (tableSize() entries each).
        const int* permutationX() const { return permuted_x; }
        const int* permutationY() const { return permuted_y; }
        const int* permutationZ() const { return permuted_z; }

        /// @brief Returns noise value at a given 3D point.
        double noise(const Point3d& p) const;

        /// @brief Returns turbulence (layered noise for more detail).
        /// @param p Input point.
        /// @param depth Number of layers (more = more detail).
        double turbulence(const Point3d& p, int depth) const;

    private:
        static const int cluster_count = 256; ///< Size of permutation tables.

        Vec3d rand_vec[cluster_count]; ///< Random gradient vectors.
        int permuted_x[cluster_count]; ///< Permutation table for x.
        int permuted_y[cluster_count]; ///< Permutation table for y.
        int permuted_z[cluster_count]; ///< Permutation table for z.

        /// @brief Shuffles an array (used to build permutation tables).
        static void permuteArray(int* arr, int n, std::mt19937& gen);

        /// @brief Generates permutation array for Perlin noise.
        static void generatePermutedPerlin(int* arr, std::mt19937& gen);

        /// @brief Interpolates noise values inside a cube.
        static double perlinInterpolate(const Vec3d c[2][2][2], double u, double v, double w);
};

#endif