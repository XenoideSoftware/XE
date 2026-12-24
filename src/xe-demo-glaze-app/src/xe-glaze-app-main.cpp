
#include <glaze/gl.hpp>
#include <glaze/raii.hpp>
#include <iostream>
#include <expected>
#include <cstdlib>
#include <concepts>
#include <memory>
#include <optional>
#include <gsl/gsl-lite.hpp>

#include "GraphicsContext.h"

#include <xe/math/Matrix.h>
#include <xe/math/Vector.h>
#include <xe/geometry/EllipsoidGenerator.h>
#include <xe/geometry/PlaneGenerator.h>

static const char *VERT_SRC = R"glsl(#version 330 core
layout(location = 0) in vec2 position; 
uniform float angle;
void main() {
    float c = cos(angle);
    float s = sin(angle);
    vec2 r = vec2(c * position.x - s * position.y,
                  s * position.x + c * position.y);
    gl_Position = vec4(r, 0.0, 1.0);
}
)glsl";

static const char *FRAG_SRC = R"glsl(#version 330 core

out vec4 fragColor;

// uniform sampler2D uTexture;

void main() {
    fragColor = vec4(1.0, 0.5, 0.2, 1.0);
}
)glsl";

class Renderer {
public:
    Renderer() {
        vao = glaze::makeUnique<gl::VertexArray>();
        gl::bindVertexArray(vao);

        vbo = glaze::makeUnique<gl::BufferId>();

        const float verts[] = {
            0.0f, 0.5f, -0.433f,
            -0.25f, 0.433f, -0.25f,
        };

        gl::bindBuffer(gl::BufferTarget::eArrayBuffer, vbo);
        gl::bufferData(gl::BufferTarget::eArrayBuffer, sizeof(verts), verts, gl::BufferUsage::eStaticDraw);
        gl::vertexAttribPointer(gl::AttribLocation(0), 2, gl::VertexAttribPointerType::eFloat, GL_FALSE, 0, nullptr);
        gl::enableVertexAttribArray(gl::AttribLocation(0));

        // Shader program
        prog = createProgram(VERT_SRC, FRAG_SRC);
        angleLoc = gl::getUniformLocation(prog, "angle");
    }

    void update(float frameTime) {
        angle += frameTime;
    }

    void draw(int w, int h) {
        gl::viewport(0, 0, w, h);

        gl::clearColor(0.15f, 0.15f, 0.2f, 1.0f);
        gl::clear(gl::ClearBufferMask::eColorBufferBit);

        gl::useProgram(prog);
        gl::uniform1f(angleLoc, angle);

        gl::bindVertexArray(vao);
        gl::drawArrays(gl::PrimitiveType::eTriangles, 0, 3);
        gl::bindVertexArray({});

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

    glaze::Unique<gl::VertexArray> vao;
    glaze::Unique<gl::BufferId> vbo;

    glaze::Unique<gl::Program> prog;
    
    gl::UniformLocation angleLoc;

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
