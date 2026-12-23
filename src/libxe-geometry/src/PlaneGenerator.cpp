
#include <xe/geometry/PlaneGenerator.h>

#include <cassert>
#include <cstdint>
#include <xe/math/Common.h>

namespace xe {
    GeometryVertexCounts computePlaneCounts(const PlaneOptions &opts) {
        assert(opts.division.x >= 1 && opts.division.y >= 1);

        GeometryVertexCounts counts;
        counts.vertexCount = static_cast<std::size_t>(opts.division.x + 1) * static_cast<std::size_t>(opts.division.y + 1);
        counts.indexCount = 6u * static_cast<std::size_t>(opts.division.x) * static_cast<std::size_t>(opts.division.y);

        return counts;
    }
} // namespace xe
