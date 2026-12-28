
#include <glaze/gl.hpp>
#include <glaze/raii.hpp>
#include <iostream>
#include <expected>
#include <cstdlib>
#include <concepts>
#include <memory>
#include <optional>
#include <vector>
#include <gsl/gsl-lite.hpp>

#include "GraphicsContext.h"

#include <xe/math/Matrix.h>
#include <xe/math/Vector.h>
#include <xe/geometry/EllipsoidGenerator.h>
#include <xe/geometry/PlaneGenerator.h>

static const char *VERT_SRC = R"glsl(#version 330 core
layout(location = 0) in vec3 position; 
layout(location = 1) in vec4 color;

uniform mat4 mvp;

uniform mat4 matA;
uniform mat4 matB;

out vec4 vertColor;

void main() {
    gl_Position = mvp * vec4(position, 1.0);
    // gl_Position = (matA * matB) * vec4(position, 1.0);
    vertColor = color;
}
)glsl";

static const char *FRAG_SRC = R"glsl(#version 330 core
in vec4 vertColor;

out vec4 fragColor;

void main() {
    fragColor = vertColor;
}
)glsl";


struct Mesh {
    glaze::Unique<gl::VertexArray> vao;
    glaze::Unique<gl::BufferId> coordBuffer;
    glaze::Unique<gl::BufferId> colorBuffer;

    gl::PrimitiveType primitive = gl::PrimitiveType::ePoints;
    size_t count = 0;
};


struct MeshData {
    std::vector<xe::Vector3> coords;
    std::vector<xe::Vector4> colors;
};


class Renderer {
public:
    Renderer() {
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

        triangleMesh = createMesh(triangleData);

        // Shader program
        prog = createProgram(VERT_SRC, FRAG_SRC);
    }

    void update(float frameTime) {
        angle += frameTime;
    }

    void draw(int w, int h) {
        gl::viewport(0, 0, w, h);

        gl::clearColor(0.15f, 0.15f, 0.2f, 1.0f);
        gl::clear(gl::ClearBufferMask::eColorBufferBit);

        gl::useProgram(prog);

        gl::uniform1f(gl::getUniformLocation(prog, "angle"), angle);

        {
            const auto aspect = static_cast<float>(w) / static_cast<float>(h);

            xe::Matrix4 mvp = xe::matIdentity();
            mvp *= xe::mat4Perspective(xe::radians(60.0f), aspect, 0.01f, 100.0f);
            mvp *= xe::mat4LookAt({ 0.0f, 1.5f, 2.5f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f });
            mvp *= xe::matRotationY(xe::radians(angle * 60.0f));
            gl::uniformMatrix4fv(gl::getUniformLocation(prog, "mvp"), 1, GL_FALSE, mvp.data());

            // NOTE: Kept for matrix op debugging
            /*
            xe::Matrix4 mvp = xe::matIdentity();
            auto matA = xe::matTranslation({0.5f, 0.0f, 0.0f});
            auto matB = xe::matRotationZ(xe::radians(angle * 60.0f));

            gl::uniformMatrix4fv(gl::getUniformLocation(prog, "matA"), 1, GL_FALSE, matA.data());
            gl::uniformMatrix4fv(gl::getUniformLocation(prog, "matB"), 1, GL_FALSE, matB.data());
            gl::uniformMatrix4fv(gl::getUniformLocation(prog, "mvp"), 1, GL_FALSE, (matA * matB).data());

            mvp *= matA;
            mvp *= matB;
            gl::uniformMatrix4fv(gl::getUniformLocation(prog, "mvp"), 1, GL_FALSE,  mvp.data());
            */
        }

        gl::bindVertexArray(triangleMesh.vao);
        gl::drawArrays(triangleMesh.primitive, 0, triangleMesh.count);
        gl::bindVertexArray({});

        gl::useProgram({});
    }

private:
    template<typename T>
    glaze::Unique<gl::BufferId> createBuffer(gl::BufferTarget target, std::span<T> values, gl::BufferUsage usage = gl::BufferUsage::eDynamicDraw) const {
        auto buffer = glaze::makeUnique<gl::BufferId>();
        gl::bindBuffer(target, buffer);
        gl::bufferData(target, sizeof(T) * values.size(), values.data(), usage);

        return buffer;
    }

    Mesh createMesh(const MeshData& data) const {
        gsl_Expects(!data.coords.empty());
        gsl_Expects(data.coords.size() == data.colors.size());

        Mesh mesh;

        mesh.primitive = gl::PrimitiveType::eTriangles;
        mesh.count = data.colors.size();

        mesh.coordBuffer = createBuffer(gl::BufferTarget::eArrayBuffer, std::span{ data.coords });
        mesh.colorBuffer = createBuffer(gl::BufferTarget::eArrayBuffer, std::span{ data.colors });

        mesh.vao = glaze::makeUnique<gl::VertexArray>();
        gl::bindVertexArray(mesh.vao);

        gl::bindBuffer(gl::BufferTarget::eArrayBuffer, mesh.coordBuffer);
        gl::vertexAttribPointer(gl::AttribLocation(0), 3, gl::VertexAttribPointerType::eFloat, GL_FALSE, 0, nullptr);
        gl::enableVertexAttribArray(gl::AttribLocation(0));

        gl::bindBuffer(gl::BufferTarget::eArrayBuffer, mesh.colorBuffer);
        gl::vertexAttribPointer(gl::AttribLocation(1), 4, gl::VertexAttribPointerType::eFloat, GL_FALSE, 0, nullptr);
        gl::enableVertexAttribArray(gl::AttribLocation(1));

        return mesh;
    }
    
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

    glaze::Unique<gl::Program> prog;

    Mesh triangleMesh;
    
    float angle = 0.0f;
};


int main() {
    auto contextExp = GraphicsContext::create("This is a test", 800, 600);

    if (!contextExp) {
        std::cerr << contextExp.error().description << std::endl;
        return 1;
    }

    GraphicsContext &context = contextExp.value();

    context.mainLoop<Renderer>();

    return 0;
}
