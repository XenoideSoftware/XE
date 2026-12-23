
#ifndef __XE_GEOMETRY_ELLIPSOIDGENERATOR_H__
#define __XE_GEOMETRY_ELLIPSOIDGENERATOR_H__

#include <span>
#include <xe/math/Math.h>

#include "Common.h"

namespace xe {
    struct EllipsoidResolution {
        int slices = 16;

        int stacks = 16;
    };

    /**
     * @brief LOD + sizing options for a procedural ellipsoid mesh.
     */
    struct EllipsoidOptions {
        //! Longitude subdivisions around the equator. Must be >= 3.
        int slices = 16;

        //! Latitude subdivisions from pole to pole. Must be >= 2.
        int stacks = 16;

        //! Per-axis radii. The unit sphere is radii == {1,1,1}.
        Vector3 radii = { 1.0f, 1.0f, 1.0f };
    };

    /**
     * @brief Compute storage sizing for a given EllipsoidOptions.
     */
    GeometryVertexCounts computeEllipsoidCounts(const EllipsoidOptions& opts);

    //! Generate indices for a plane based on a triangle list primitive
    template<typename T> void generateEllipsoidIndices(const EllipsoidResolution& resolution, std::span<T> indices) {
        int slices = resolution.slices;
        int stacks = resolution.stacks;
        
        const int stride = slices + 1;

        std::size_t index = 0;
        for (int i = 0; i < stacks; ++i) {
            for (int j = 0; j < slices; ++j) {
                const std::uint32_t p0 = (i + 0) * stride + (j + 0);
                const std::uint32_t p1 = (i + 0) * stride + (j + 1);
                const std::uint32_t p2 = (i + 1) * stride + (j + 0);
                const std::uint32_t p3 = (i + 1) * stride + (j + 1);

                indices[index++] = static_cast<T>(p0);
                indices[index++] = static_cast<T>(p2);
                indices[index++] = static_cast<T>(p1);

                indices[index++] = static_cast<T>(p1);
                indices[index++] = static_cast<T>(p2);
                indices[index++] = static_cast<T>(p3);
            }
        }
    }

    template <typename T> void generateEllipsoidVertices(const EllipsoidOptions& opts, std::span<TVector3<T>> coords) {
        assert(opts.slices >= 3);
        assert(opts.stacks >= 2);

        const int slices = opts.slices;
        const int stacks = opts.stacks;
        const xe::TVector<T, 3> radii{ static_cast<T>(opts.radii.x), static_cast<T>(opts.radii.y), static_cast<T>(opts.radii.z) };
        const xe::TVector<T, 3> invSquaredRadii{ T(1) / (radii.x * radii.x), T(1) / (radii.y * radii.y), T(1) / (radii.z * radii.z) };

        const auto counts = computeEllipsoidCounts(opts);

        const T twoPi = T(2) * pi<T>;

        for (int i = 0; i < stacks + 1; ++i) {
            const T tv = ratio<T>(i, stacks);
            const T phi = tv * pi<T>;
            const T sinPhi = std::sin(phi);
            const T cosPhi = std::cos(phi);

            for (int j = 0; j < slices + 1; ++j) {
                const T tu = ratio<T>(j, slices);
                const T theta = tu * twoPi;
                const T sinTheta = std::sin(theta);
                const T cosTheta = std::cos(theta);

                const std::size_t vertIndex = static_cast<std::size_t>(i) * static_cast<std::size_t>(slices + 1) + static_cast<std::size_t>(j);

                coords[vertIndex] = { radii.x * sinPhi * cosTheta, radii.y * cosPhi, radii.z * sinPhi * sinTheta };
            }
        }
    }
} // namespace xe

#endif
