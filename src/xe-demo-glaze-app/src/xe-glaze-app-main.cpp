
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
layout(location = 0) in vec3 position; 
layout(location = 1) in vec4 color;

uniform mat4 modelView;
uniform mat4 projection;

out vec4 vertColor;

void main() {
    gl_Position = vec4(position, 1.0) * modelView * projection;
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

template<int R, int C>
struct MatrixLayout_ColumnMajor {
    constexpr size_t operator()(size_t row, size_t col) const {
        return col * R + row;
    }
};

template<int R, int C>
struct MatrixLayout_RowMajor {
    constexpr size_t operator()(size_t row, size_t col) const {
        return row * C + col;
    }
};

template<typename T, typename Indexer>
class VectorView {
public:
    VectorView(T* values) : values(values) {
        gsl_Expects(values);
    }

    T& operator[](const size_t j) {
        constexpr Indexer indexer;
        return values[indexer(j)];
    }

private:
    T* values = nullptr;
};

template <
    typename T, 
    int N, 
    int M, 
    template<int R, int C> class Layout,
    class Derived
>
struct MatrixOrder_ColumnRow : public Derived {
    static constexpr int C = N;
    static constexpr int R = M;
    static constexpr Layout<R, C> layout;

    struct VectorIndexer {
        constexpr size_t operator() (size_t j) const {
            const size_t col = 0;
            const size_t row = j;

            return layout(row, col);
        }
    };

    VectorView<T, VectorIndexer> operator[](const size_t i) {
        T* values = static_cast<Derived*>(this)->data();

        const size_t col = i;
        const size_t row = 0;

        values += layout(row, col);

        return VectorView<T, VectorIndexer>{values};
    }
};

template <
    typename T,
    int N,
    int M,
    template<int R, int C> class Layout,
    class Derived
>
struct MatrixOrder_RowColumn : public Derived {
    static constexpr int R = N;
    static constexpr int C = M;
    static constexpr Layout<R, C> layout;

    struct VectorIndexer {
        constexpr size_t operator() (size_t j) const {
            const size_t row = 0;
            const size_t col = j;

            return layout(row, col);
        }
    };

    VectorView<T, VectorIndexer> operator[](const size_t i) {
        T* values = static_cast<Derived*>(this)->data();

        const size_t row = i;
        const size_t col = 0;

        values += layout(row, col);

        return VectorView<T, VectorIndexer>{values};
    }
};

template<
    typename T, int N, int M,

    template <int R, int C> class Layout,

    template <
        typename T,
        int N,
        int M,
        template<int R, int C> class Layout,
        class Derived
    > class Order
>
class Matrix {
public:
    const T* data() const {

    }

private:
    T values[N * M];
};

class Renderer {
public:
    Renderer() {
        vao = glaze::makeUnique<gl::VertexArray>();
        gl::bindVertexArray(vao);

        const float coords[] = {
            0.0f, 0.5f, 0.0f,
            -0.433f, -0.25f, 0.0f,
            0.433f, -0.25f, 0.0f
        };

        coordBuffer = glaze::makeUnique<gl::BufferId>();
        gl::bindBuffer(gl::BufferTarget::eArrayBuffer, coordBuffer);
        gl::bufferData(gl::BufferTarget::eArrayBuffer, sizeof(coords), coords, gl::BufferUsage::eStaticDraw);
        gl::vertexAttribPointer(gl::AttribLocation(0), 3, gl::VertexAttribPointerType::eFloat, GL_FALSE, 0, nullptr);
        gl::enableVertexAttribArray(gl::AttribLocation(0));

        const float colors[] = {
            1.0f, 0.0f, 0.0f, 1.0f,
            0.0f, 1.0f, 0.0f, 1.0f,
            0.0f, 0.0f, 1.0f, 1.0f,
        };

        colorBuffer = glaze::makeUnique<gl::BufferId>();
        gl::bindBuffer(gl::BufferTarget::eArrayBuffer, colorBuffer);
        gl::bufferData(gl::BufferTarget::eArrayBuffer, sizeof(colors), colors, gl::BufferUsage::eStaticDraw);
        gl::vertexAttribPointer(gl::AttribLocation(1), 4, gl::VertexAttribPointerType::eFloat, GL_FALSE, 0, nullptr);
        gl::enableVertexAttribArray(gl::AttribLocation(1));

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
            xe::Matrix4 modelView = xe::mat4Identity();

            modelView *= xe::mat4RotationY(xe::radians(angle * 60.0f));
            modelView *= xe::mat4LookAtRH({ 0.0f, 0.0f, 5.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f });

            gl::uniformMatrix4fv(gl::getUniformLocation(prog, "modelView"), 1, GL_FALSE, modelView.data());
        }

        {
            const auto projection = xe::mat4Perspective(xe::radians(60.0f), 1.333f, 0.01f, 100.0f);
            gl::uniformMatrix4fv(gl::getUniformLocation(prog, "projection"), 1, GL_FALSE, projection.data());
        }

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
    glaze::Unique<gl::BufferId> coordBuffer;
    glaze::Unique<gl::BufferId> colorBuffer;
    glaze::Unique<gl::Program> prog;
    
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
