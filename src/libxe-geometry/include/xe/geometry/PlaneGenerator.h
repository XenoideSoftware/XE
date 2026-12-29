
#ifndef __XE_GEOMETRY_PLANEGENERATOR_H__
#define __XE_GEOMETRY_PLANEGENERATOR_H__

#include <span>

#include <xe/math/Math.h>

#include "Common.h"

namespace xe {
    struct PlaneResolution {
        int slices = 1;
        int stacks = 1;
    };

    /**
     * @brief LOD + sizing options for a procedural plane mesh.
     */
    struct PlaneOptions {
        //! Grid resolution (slices x stacks). Each component must be >= 1.
        Vector2i division = {1, 1};

        //! Full extent of the plane along X and Y.
        Vector2 size = {1.0f, 1.0f};
    };

    /**
     * @brief Compute storage sizing for a given PlaneOptions.
     */
    GeometryVertexCounts computePlaneCounts(const PlaneOptions &opts);

    /**
     * @brief Fill caller-owned storage with plane vertex and index data.
     */
    template <typename T> void generatePlaneVertices(const PlaneOptions& opts, std::span<TVector3<T>> coords) {
        assert(opts.division.x >= 1 && opts.division.y >= 1);

        const int slices = opts.division.x;
        const int stacks = opts.division.y;
        const T halfWidth = static_cast<T>(opts.size.x) * T(0.5);
        const T halfHeight = static_cast<T>(opts.size.y) * T(0.5);

        for (int i = 0; i < slices + 1; ++i) {
            const T ti = ratio<T>(i, slices);

            for (int j = 0; j < stacks + 1; ++j) {
                const T tj = ratio<T>(j, stacks);

                const std::size_t vertIndex = static_cast<std::size_t>(i) + static_cast<std::size_t>(j) * static_cast<std::size_t>(slices + 1);

                coords[vertIndex] = {
                    lerp(-halfHeight, halfHeight, tj), T(0), lerp(halfWidth, -halfWidth, ti)
                };
            }
        }
    }

    template <typename T> void generatePlaneTexCoords(const PlaneOptions& opts, std::span<TVector2<T>> texCoords) {
        assert(opts.division.x >= 1 && opts.division.y >= 1);

        const int slices = opts.division.x;
        const int stacks = opts.division.y;

        for (int i = 0; i < slices + 1; ++i) {
            const T ti = ratio<T>(i, slices);

            for (int j = 0; j < stacks + 1; ++j) {
                const T tj = ratio<T>(j, stacks);

                const std::size_t vertIndex = static_cast<std::size_t>(i) + static_cast<std::size_t>(j) * static_cast<std::size_t>(slices + 1);

                texCoords[vertIndex] = {
                    tj, ti
                };
            }
        }
    }

    //! Generate indices for a plane based on a triangle list primitive
    template<typename T> void generatePlaneIndices(const PlaneResolution& resolution, std::span<T> indices) {
        const int slices = resolution.slices;
        const int stacks = resolution.stacks;

        const int stride = slices + 1;

        std::size_t index = 0;
        for (int i = 0; i < slices; ++i) {
            for (int j = 0; j < stacks; ++j) {
                const std::uint32_t p0 = (i + 0) + (j + 0) * stride;
                const std::uint32_t p1 = (i + 1) + (j + 0) * stride;
                const std::uint32_t p2 = (i + 0) + (j + 1) * stride;
                const std::uint32_t p3 = (i + 1) + (j + 1) * stride;

                indices[index++] = static_cast<T>(p0);
                indices[index++] = static_cast<T>(p1);
                indices[index++] = static_cast<T>(p2);

                indices[index++] = static_cast<T>(p1);
                indices[index++] = static_cast<T>(p3);
                indices[index++] = static_cast<T>(p2);
            }
        }
    }
} // namespace xe

#endif
