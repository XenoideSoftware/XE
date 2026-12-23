
#pragma once 

namespace xe {
    struct GeometryVertexCounts {
        int vertexCount = 0;
        int indexCount = 0;
    };

    template <typename T> T ratio(int a, int b) {
        return static_cast<T>(a) / static_cast<T>(b);
    }
}
