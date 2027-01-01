
#include <glaze/gl.hpp>
#include <glaze/raii.hpp>
#include <iostream>
#include <expected>
#include <cstdlib>
#include <concepts>
#include <memory>
#include <optional>
#include <vector>
#include <map>
#include <gsl/gsl-lite.hpp>

#include "GraphicsContext.h"

#include <xe/math/Matrix.h>
#include <xe/math/Vector.h>
#include <xe/geometry/EllipsoidGenerator.h>
#include <xe/geometry/PlaneGenerator.h>

static const char *VERT_SRC = R"glsl(#version 330 core
layout(location = 0) in vec3 position; 
layout(location = 1) in vec4 color;
layout(location = 2) in vec2 texCoord;

uniform mat4 mvp;

uniform mat4 matA;
uniform mat4 matB;

out vec4 vertColor;
out vec2 vertTexCoord;

void main() {
    vertTexCoord = texCoord;
    gl_Position = mvp * vec4(position, 1.0);
    // gl_Position = (matA * matB) * vec4(position, 1.0);
    vertColor = color;
}
)glsl";

static const char *FRAG_SRC = R"glsl(#version 330 core

in vec4 vertColor;
in vec2 vertTexCoord;

uniform sampler2D textureMap;

out vec4 fragColor;

void main() {
    fragColor = vertColor * texture(textureMap, vertTexCoord);
}
)glsl";


struct Camera {
    xe::Vector3 position = { 0.0f, 0.82f, 1.0f };
    xe::Vector3 lookAt = { 0.0f, 0.82f, 0.0f };
    xe::Vector3 up = {0.0f, 1.0f, 0.0f};

    xe::Matrix4 computeTransform() const {
        return xe::mat4LookAt(position, lookAt, up);
    }
};

struct VertexBufferData {
    //! raw data
    const void* data = nullptr;

    //! the total data size, in bytes.
    size_t size = 0;

    //! the number of elements, 
    //! never <= 0:
    //! - if > 1, then a buffer is instanciated. 
    //! - else = 1, then a uniform* call is generated
    int count = 0;

    explicit VertexBufferData(const void* data, size_t size, int count) : data(data), size(size), count(count) {
        gsl_Expects(data);
        gsl_Expects(size > 0);
        gsl_Expects(count > 0);
        gsl_Expects(size % count == 0);


    }
};

struct VertexAttrib {
    gl::AttribLocation location = gl::AttribLocation{ 0 };
    int dim = 3;
    bool normalized = false;
    gl::VertexAttribPointerType type = gl::VertexAttribPointerType::eFloat;

    //! the attribute data
    const void* data = nullptr;

    //! attribute data size, in bytes
    size_t size = 0;

    //! the number of elements, never <= 0: If > 1, then a buffer is instanciated. else =1, then a uniform* call is generated
    int count = 0;
};

enum class IndexType {
    UInt16,
    UInt32,
};

struct Mesh {
    gl::VertexArray vao;

    std::optional<IndexType> indexType;

    gl::PrimitiveType primitive = gl::PrimitiveType::ePoints;
    size_t count = 0;

    //! 2D texture map 
    gl::Texture texture;

    ~Mesh() {
        // FIXME: Don't ignore gl resource lifetime management - check glaze::Unique
        /*
        gl::deleteBuffers(coordBuffer);
        coordBuffer = {};

        gl::deleteBuffers(colorBuffer);
        colorBuffer = {};

        gl::deleteVertexArrays(vao);
        vao = {};
        */
    }
};

struct RenderItem {
    int meshIndex = 0;
    
    xe::Vector3 position;
    float rotationY = 0.0f;
    float rotationRate = 1.0f;
    
    xe::Matrix4 computeTransform() const {
        xe::Matrix4 model = xe::matIdentity();

        model *= xe::matTranslation(position);
        model *= xe::matRotationY(xe::radians(rotationY));

        return model;
    }
};

struct MeshData {
    std::vector<xe::Vector3> coords;
    std::vector<xe::Vector4> colors;
    std::vector<xe::Vector2> texCoords;
    std::vector<std::uint32_t> indices;
};

MeshData makeMeshDataTriangle() {
    MeshData triangleData;

    triangleData.coords = {
        { 0.0f, 0.5f, 0.0f },
        { -0.433f, -0.25f, 0.0f },
        { 0.433f, -0.25f, 0.0f }
    };

    triangleData.colors = {
        { 1.0f, 0.0f, 0.0f, 1.0f },
        { 0.0f, 1.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, 1.0f, 1.0f },
    };

    triangleData.texCoords = {
    { 0.5f, 0.5f},
    };

    triangleData.indices = {
        0, 1, 2
    };

    return triangleData;
}


MeshData makeMeshDataEllipsoid() {
    MeshData meshData;

    xe::EllipsoidOptions opts;
    opts.radii = { 0.5f, 0.5f, 0.5f };
    opts.slices = 32;
    opts.stacks = 32;

    xe::GeometryVertexCounts counts = xe::computeEllipsoidCounts(opts);

    meshData.coords.resize(counts.vertexCount);
    meshData.colors.resize(counts.vertexCount);

    xe::generateEllipsoidVertices(opts, std::span{ meshData.coords });

    for (size_t i = 0; i < meshData.colors.size(); i++) {
        xe::Vector3 v = meshData.coords[i];
        v.x = std::abs(v.x);
        v.y = std::abs(v.y);
        v.z = std::abs(v.z);

        v = xe::normalize(v);

        meshData.colors[i] = { v.x, v.y, v.z, 1.0f };
    }


    meshData.texCoords = {
        {0.5f, 0.5f}
    };

    meshData.indices.resize(counts.indexCount);
    xe::generateEllipsoidIndices(xe::EllipsoidResolution{.slices = opts.slices, .stacks = opts.stacks }, std::span{ meshData.indices });

    return meshData;
}


MeshData makeMeshDataFloorGrid() {
    xe::PlaneResolution resolution;
    resolution.slices = 1;
    resolution.stacks = 1;

    xe::PlaneOptions opts;
    opts.size = { 1.0f, 1.0f };
    opts.division = { resolution.slices, resolution.stacks };

    xe::GeometryVertexCounts counts = xe::computePlaneCounts(opts);

    MeshData meshData;

    // generate coords
    meshData.coords.resize(counts.vertexCount);
    xe::generatePlaneVertices(opts, std::span{ meshData.coords });

    // a single color for the whole floor
    meshData.colors.resize(1);
    meshData.colors[0] = { 1.0f, 1.0f, 1.0f, 1.0f };

    // generate texture coordinates
    meshData.texCoords.resize(counts.vertexCount);
    xe::generatePlaneTexCoords(opts, std::span{ meshData.texCoords });

    // generate mesh indices
    meshData.indices.resize(counts.indexCount);
    xe::generatePlaneIndices(resolution, std::span{meshData.indices});

    return meshData;
}

//! RGBA image data 
//! Input for texture maps
struct ImageData {
    int width = 0;
    int height = 0;

    std::vector<std::uint8_t> pixels;
};

ImageData makeImageDataCheckerboard() {
    const int checkerSize = 16;

    ImageData imageData;
    imageData.width = 256;
    imageData.height = 256;
    imageData.pixels.resize(imageData.width * imageData.height * 4);

    bool sign = true;

    int pixelOffset = 0;

    for (int i = 0; i < imageData.width; i++) {
        for (int j = 0; j < imageData.height; j++) {
            const int tileX = i / checkerSize;
            const int tileY = j / checkerSize;

            const bool sign = (tileX + tileY) % 2;

            const std::uint8_t c = sign ? 255 : 0;
            imageData.pixels[pixelOffset++] = c;
            imageData.pixels[pixelOffset++] = c;
            imageData.pixels[pixelOffset++] = c;
            imageData.pixels[pixelOffset++] = 255;
        }
    }

    return imageData;
}

gl::BufferId createBuffer(gl::BufferTarget target, const void* data, const size_t size, gl::BufferUsage usage = gl::BufferUsage::eDynamicDraw) {
    gl::BufferId buffer = gl::createBuffers();

    gl::bindBuffer(target, buffer);
    gl::bufferData(target, size, data, usage);
    gl::bindBuffer(target, {});

    return buffer;
}

template<typename T>
gl::BufferId createBuffer(gl::BufferTarget target, std::span<T> values, gl::BufferUsage usage = gl::BufferUsage::eDynamicDraw) {
    return createBuffer(target, values.data(), sizeof(T) * values.size(), usage);
}

struct CreateMeshParams {
    int vertexCount = 0;

    std::vector<VertexAttrib> attribs;
    std::optional<VertexBufferData> indexData;

    CreateMeshParams() {}

    CreateMeshParams(const MeshData& meshData) {
        gsl_Expects(!meshData.coords.empty());
        gsl_Expects(!meshData.colors.empty());
        gsl_Expects(!meshData.texCoords.empty());
        
        VertexAttrib coordAttrib;
        coordAttrib.location = gl::AttribLocation{ 0 };
        coordAttrib.dim = 3;
        coordAttrib.data = meshData.coords.data();
        coordAttrib.type = gl::VertexAttribPointerType::eFloat;
        coordAttrib.count = meshData.coords.size();
        coordAttrib.size = coordAttrib.count * sizeof(xe::Vector3);
        attribs.push_back(coordAttrib);

        VertexAttrib colorAttrib;
        colorAttrib.location = gl::AttribLocation{ 1 };
        colorAttrib.dim = 4;
        colorAttrib.data = meshData.colors.data();
        colorAttrib.type = gl::VertexAttribPointerType::eFloat;
        colorAttrib.count = meshData.colors.size();
        colorAttrib.size = colorAttrib.count * sizeof(xe::Vector4);
        attribs.push_back(colorAttrib);

        VertexAttrib texCoordAttrib;
        texCoordAttrib.location = gl::AttribLocation{ 2 };
        texCoordAttrib.dim = 2;
        texCoordAttrib.data = meshData.texCoords.data();
        texCoordAttrib.type = gl::VertexAttribPointerType::eFloat;
        texCoordAttrib.count = meshData.texCoords.size();
        texCoordAttrib.size = texCoordAttrib.count * sizeof(xe::Vector2);
        attribs.push_back(texCoordAttrib);

        if (!meshData.indices.empty()) {
            const auto& indices = meshData.indices;

            const size_t size = sizeof(uint32_t) * indices.size();
            const int count = indices.size();

            indexData = VertexBufferData{ indices.data(), size, count };

            vertexCount = count;
        }
        else {
            vertexCount = meshData.coords.size();
        }
    }
};

Mesh createMesh(const CreateMeshParams &params) {
    Mesh mesh;

    mesh.count = params.vertexCount;
    mesh.primitive = gl::PrimitiveType::eTriangles;

    mesh.vao = gl::createVertexArrays();
    gl::bindVertexArray(mesh.vao);

    // create the buffers
    for (const VertexAttrib& attrib : params.attribs) {
        if (attrib.count > 1) {
            const auto target = gl::BufferTarget::eArrayBuffer;
            gl::BufferId buffer = createBuffer(target, attrib.data, attrib.size);

            gl::bindBuffer(target, buffer);
            gl::vertexAttribPointer(attrib.location, attrib.dim, attrib.type, attrib.normalized ? GL_TRUE : GL_FALSE, 0, nullptr);
            gl::enableVertexAttribArray(attrib.location);
        }
        else {
            switch (attrib.type) {
            case gl::VertexAttribPointerType::eFloat: {
                const auto data = static_cast<const GLfloat*>(attrib.data);

                switch (attrib.dim) {
                case 1: gl::vertexAttrib1fv(attrib.location, data); break;
                case 2: gl::vertexAttrib2fv(attrib.location, data); break;
                case 3: gl::vertexAttrib3fv(attrib.location, data); break;
                case 4: gl::vertexAttrib4fv(attrib.location, data); break;
                default: gsl_FailFast();
                }

                break;
            }
            
            default: gsl_FailFast();
            }

            gl::disableVertexAttribArray(attrib.location);
        }
    }

    // create the index buffer
    if (params.indexData) {
        mesh.count = params.indexData->count;

        const size_t typeSize = params.indexData->size / params.indexData->count;

        switch (typeSize) {
        case 2: mesh.indexType = IndexType::UInt32; break;
        case 4: mesh.indexType = IndexType::UInt32; break;
        default: gsl_FailFast();
        }

        const auto target = gl::BufferTarget::eElementArrayBuffer;
        const auto data = params.indexData->data;
        const auto size = params.indexData->size;

        gl::BufferId indexBuffer = createBuffer(target, data, size);
        gl::bindBuffer(target, indexBuffer);
    }

    // cleanup the global state
    gl::bindVertexArray({});
    gl::bindBuffer(gl::BufferTarget::eArrayBuffer, {});
    gl::bindBuffer(gl::BufferTarget::eElementArrayBuffer, {});

    for (const VertexAttrib& attrib : params.attribs) {
        gl::disableVertexAttribArray(attrib.location);
    }

    return mesh;
}

gl::DrawElementsType toDrawElementsType(IndexType indexType) {
    switch (indexType) {
    case IndexType::UInt16: return gl::DrawElementsType::eUnsignedShort;
    case IndexType::UInt32: return gl::DrawElementsType::eUnsignedInt;
    }
}

class Renderer {
public:
    Renderer() {
        meshes = {
            createMesh(makeMeshDataTriangle()),
            createMesh(makeMeshDataEllipsoid())
        };

        // arrange all meshes across a grid 
        // assume that all meshes have a 1x1x1 size, and centered at 0, 0, 0 in their local coordinates
        const int size = std::sqrt(meshes.size()) + 1;
        const int width = size;
        const int height = size;

        int meshIndex = 0;

        for (int i = 0; i < width; i++) {
            for (int j = 0; j < height; j++) {
                if (meshIndex >= meshes.size()) {
                    continue;
                }

                RenderItem item;
                item.meshIndex = meshIndex++;
                item.position = { i * 1.5f, 0.0f, j * 1.5f };
                item.rotationRate = 1.0f;
                item.rotationY = 0.0f;

                renderItems.push_back(item);
            }
        }

        // the floor
        {
            // floor texture
            gl::Texture floorTexture = createTexture(makeImageDataCheckerboard());

            // floor mesh
            Mesh floorMesh = createMesh(makeMeshDataFloorGrid());

            floorMesh.texture = floorTexture;

            meshes.push_back(floorMesh);
            meshIndex = static_cast<int>(meshes.size()) - 1;

            RenderItem item;
            item.meshIndex = meshIndex++;
            item.position = { 0.0f, 0.0f, 0.0f };
            item.rotationRate = 0.0f;
            item.rotationY = 0.0f;

            renderItems.push_back(item);
        }
        
        // dummy texture
        ImageData dummyImageData;
        dummyImageData.width = 1;
        dummyImageData.height = 1;
        dummyImageData.pixels = { 255, 255, 255, 255 };
        dummyTexture = createTexture(dummyImageData);

        // Shader program
        prog = createProgram(VERT_SRC, FRAG_SRC);
    }

    void update(float frameTime, ActionFlags actionFlags) {
        for (RenderItem& item : renderItems) {
            item.rotationY += 60.0f * frameTime * item.rotationRate;
        }

        if (isActivated(actionFlags, CameraTurnLeft) || isActivated(actionFlags, CameraTurnRight)) {
            float turnSpeed = 0.0f;

            if (isActivated(actionFlags, CameraTurnLeft)) {
                turnSpeed = -60.0f;
            }

            if (isActivated(actionFlags, CameraTurnRight)) {
                turnSpeed = 60.0f;
            }

            const float yaw = turnSpeed * frameTime;
            const float distance = norm(camera.lookAt - camera.position);

            xe::Vector3 direction = normalize(camera.lookAt - camera.position);
            xe::Matrix4 rotation = xe::matRotationY(xe::radians(yaw));
            xe::Vector4 direction4 = rotation * xe::Vector4(direction, 0.0f);

            direction = {
                direction4.x, direction4.y, direction4.z
            };

            camera.lookAt = camera.position + distance * direction;
        }


        if (isActivated(actionFlags, CameraStepRight) || isActivated(actionFlags, CameraStepLeft)) {
            const xe::Vector3 side = frameTime * xe::cross(normalize(camera.lookAt - camera.position), camera.up);

            if (isActivated(actionFlags, CameraStepRight)) {
                camera.position += side;
                camera.lookAt += side;
            }

            if (isActivated(actionFlags, CameraStepLeft)) {
                camera.position -= side;
                camera.lookAt -= side;
            }
        }

        if (isActivated(actionFlags, CameraMoveBackward) || isActivated(actionFlags, CameraMoveForward)) {
            const xe::Vector3 displacement = frameTime * normalize(camera.lookAt - camera.position);

            if (isActivated(actionFlags, CameraMoveForward)) {
                camera.position += displacement;
                camera.lookAt += displacement;
            }

            if (isActivated(actionFlags, CameraMoveBackward)) {
                camera.position -= displacement;
                camera.lookAt -= displacement;
            }
        }
    }

    void draw(int w, int h) {
        gl::viewport(0, 0, w, h);

        gl::enable(gl::EnableCap::eTexture2d);
        gl::enable(gl::EnableCap::eDepthTest);

        gl::clearColor(0.15f, 0.15f, 0.2f, 1.0f);
        gl::clear(gl::ClearBufferMask::eColorBufferBit | gl::ClearBufferMask::eDepthBufferBit);

        gl::useProgram(prog);

        const auto aspect = static_cast<float>(w) / static_cast<float>(h);

        xe::Matrix4 projectionView = xe::matIdentity();
        projectionView *= xe::mat4Perspective(xe::radians(60.0f), aspect, 0.01f, 100.0f);
        projectionView *= camera.computeTransform();

        for (const RenderItem& item : renderItems) {
            const auto mvp = projectionView * item.computeTransform();
            gl::uniformMatrix4fv(gl::getUniformLocation(prog, "mvp"), 1, GL_FALSE, mvp.data());

            const Mesh& mesh = meshes[item.meshIndex];
            gsl_Expects(mesh.count > 0);

            // apply the texture
            gl::Texture texture = mesh.texture ? mesh.texture : dummyTexture;
            gl::activeTexture(gl::TextureUnit::eTexture0);
            gl::bindTexture(gl::TextureTarget::eTexture2d, texture);
            gl::uniform1i(gl::getUniformLocation(prog, "textureMap"), 0);

            // render the mesh
            gl::bindVertexArray(mesh.vao);

            if (mesh.indexType) {
                const auto type = toDrawElementsType(mesh.indexType.value());
                gl::drawElements(mesh.primitive, mesh.count, type, nullptr);
            }
            else {
                gl::drawArrays(mesh.primitive, 0, mesh.count);
            }

            gl::bindVertexArray({});
        }

        gl::useProgram({});
    }

private:
    glaze::Unique<gl::Shader> compileShader(gl::ShaderType type, const char* src) {
        auto shader = glaze::makeUnique<gl::Shader>(type);

        gl::shaderSource(shader, 1, &src, nullptr);
        gl::compileShader(shader);

        if (!gl::getShaderiv(shader, gl::ShaderParameterName::eCompileStatus)) {
            std::cerr << "Shader compile error:\n" << gl::getShaderInfoLog(shader) << std::endl;
            std::exit(1);
        }

        return shader;
    }

    glaze::Unique<gl::Program> createProgram(std::string_view vertexShaderSrc, std::string_view fragmentShaderSrc) {
        auto prog = glaze::makeUnique<gl::Program>();

        glaze::Unique<gl::Shader> vert = compileShader(gl::ShaderType::eVertexShader, vertexShaderSrc.data());
        glaze::Unique<gl::Shader> frag = compileShader(gl::ShaderType::eFragmentShader, fragmentShaderSrc.data());

        gl::attachShader(prog, vert);
        gl::attachShader(prog, frag);

        gl::linkProgram(prog);

        if (!gl::getProgramiv(prog, gl::ProgramProperty::eLinkStatus)) {
            std::cerr << "Shader Program Link error:\n" << gl::getProgramInfoLog(prog) << std::endl;

            std::exit(1);
        }

        return prog;
    }

    //! creates a white 1x1, single color opaque texture
    gl::Texture createTexture(const ImageData &imageData) const {
        gl::Texture texture = gl::genTextures();

        const auto target = gl::TextureTarget::eTexture2d;

        gl::bindTexture(target, texture);
        gl::texImage2D(target, 0, gl::InternalFormat::eRgba8, imageData.width, imageData.height, 0, gl::PixelFormat::eRgba, gl::PixelType::eUnsignedByte, imageData.pixels.data());

        gl::generateMipmap(target);

        // gl::texParameteri(target, gl::TextureParameterName::eTextureMinFilter, GL_LINEAR);
        // gl::texParameteri(target, gl::TextureParameterName::eTextureMagFilter, GL_LINEAR);

        gl::texParameteri(target, gl::TextureParameterName::eTextureMinFilter, GL_LINEAR_MIPMAP_LINEAR);
        gl::texParameteri(target, gl::TextureParameterName::eTextureMagFilter, GL_LINEAR_MIPMAP_LINEAR);
        
        gl::texParameteri(target, gl::TextureParameterName::eTextureWrapS, GL_REPEAT);
        gl::texParameteri(target, gl::TextureParameterName::eTextureWrapT, GL_REPEAT);
        gl::bindTexture(target, {});

        return texture;
    }

    gl::Texture dummyTexture;

    glaze::Unique<gl::Program> prog;

    Camera camera;

    std::vector<Mesh> meshes;
    std::vector<RenderItem> renderItems;
};


int main() {
    auto contextExp = GraphicsContext::create("This is a test", 2400, 1600);

    if (!contextExp) {
        std::cerr << contextExp.error().description << std::endl;
        return 1;
    }

    GraphicsContext &context = contextExp.value();

    context.mainLoop<Renderer>();

    return 0;
}
