
#pragma once

#include <cstdint>

#include <expected>
#include <xe/graphics/types.h>

namespace xe {
    /**
     * @brief render device dispatch table
     * Allows to abstract away the underlying graphics API without resorting to polymorphism.
     */
    struct RenderDeviceBackendVTable {
        std::expected<RenderDeviceBackendContext *, BackendError> (*createContext)() = nullptr;
        void (*destroyContext)(RenderDeviceBackendContext *) = nullptr;

        std::expected<BufferHandle, BackendError> (*createBuffer)(RenderDeviceBackendContext *, const BufferDescriptor &) = nullptr;
        void (*destroyBuffer)(RenderDeviceBackendContext *, BufferHandle) = nullptr;
        void (*readBuffer)(RenderDeviceBackendContext *, BufferHandle, const BufferReadDescriptor &) = nullptr;

        std::expected<ShaderHandle, BackendError> (*createShaderProgram)(RenderDeviceBackendContext *, const ShaderProgramDescriptor &) = nullptr;
        void (*destroyShaderProgram)(RenderDeviceBackendContext *, ShaderHandle) = nullptr;

        std::expected<TextureHandle, BackendError> (*createTexture)(RenderDeviceBackendContext *, const TextureDescriptor &) = nullptr;
        void (*destroyTexture)(RenderDeviceBackendContext *, TextureHandle) = nullptr;
        void (*updateTexture)(RenderDeviceBackendContext *, TextureHandle, const TextureUpdateDescriptor &) = nullptr;
        void (*readTexture)(RenderDeviceBackendContext *, TextureHandle, const TextureReadDescriptor &) = nullptr;

        std::expected<VertexLayoutHandle, BackendError> (*createVertexLayout)(RenderDeviceBackendContext *, const VertexLayoutDescriptor &) = nullptr;
        void (*destroyVertexLayout)(RenderDeviceBackendContext *, VertexLayoutHandle) = nullptr;

        std::expected<GeometryHandle, BackendError> (*createGeometry)(RenderDeviceBackendContext *, const GeometryDescriptor &) = nullptr;
        void (*destroyGeometry)(RenderDeviceBackendContext *, GeometryHandle) = nullptr;

        std::expected<PipelineHandle, BackendError> (*createPipeline)(RenderDeviceBackendContext *, const PipelineDescriptor &) = nullptr;
        void (*destroyPipeline)(RenderDeviceBackendContext *, PipelineHandle) = nullptr;

        void (*submitCommand)(RenderDeviceBackendContext *ctx, const CommandBuffer::Command *command, size_t count) = nullptr;

        // TODO: These should be part of the command buffer. Left here for testing purposes
        std::expected<UniformLocation, BackendError> (*resolveUniformLocation)(RenderDeviceBackendContext *, ShaderHandle, const char *name) = nullptr;
        void (*applyUniforms)(
            RenderDeviceBackendContext *, ShaderHandle, const UniformValueSubmission *values, size_t valueCount, const UniformMatrixSubmission *matrices, size_t matrixCount
        ) = nullptr;
        void (*bindUniformBuffer)(RenderDeviceBackendContext *, uint32_t bindingPoint, BufferHandle, size_t offset, size_t size) = nullptr;

        // TODO: Review if these are necessary or not
        void (*beginFrame)(RenderDeviceBackendContext *) = nullptr;
        void (*endFrame)(RenderDeviceBackendContext *) = nullptr;
        void (*present)(RenderDeviceBackendContext *) = nullptr;
    };
} // namespace xe
