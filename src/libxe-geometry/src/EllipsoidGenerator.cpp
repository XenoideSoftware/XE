
#include <xe/geometry/EllipsoidGenerator.h>

#include <cassert>
#include <cmath>
#include <cstdint>
#include <xe/math/Common.h>
#include <xe/math/Vector.h>

namespace xe {
    namespace {
        template <typename T> T ratio(int a, int b) {
            return static_cast<T>(a) / static_cast<T>(b);
        }

        template <typename IndexT> void writeEllipsoidIndices(IndexT *indices, int slices, int stacks) {

        }
    } // namespace

    GeometryVertexCounts computeEllipsoidCounts(const EllipsoidOptions &opts) {
        assert(opts.slices >= 3);
        assert(opts.stacks >= 2);

        GeometryVertexCounts counts;

        counts.vertexCount = static_cast<std::size_t>(opts.slices + 1) * static_cast<std::size_t>(opts.stacks + 1);
        counts.indexCount = 6u * static_cast<std::size_t>(opts.slices) * static_cast<std::size_t>(opts.stacks);

        return counts;
    }
} // namespace xe
