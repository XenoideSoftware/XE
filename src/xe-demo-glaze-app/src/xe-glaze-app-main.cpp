
#include <glaze/gl.hpp>
#include <glaze/raii.hpp>
#include <GLFW/glfw3.h>
#include <iostream>
#include <expected>
#include <cstdlib>
#include <concepts>
#include <memory>
#include <optional>
#include <gsl/gsl-lite.hpp>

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
void main() {
    fragColor = vec4(1.0, 0.5, 0.2, 1.0);
}
)glsl";

static glaze::Unique<gl::Shader> compileShader(gl::ShaderType type, const char *src) {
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

template<typename T, typename U>
const T* value_or(const T* value, const U* fallback) {
    return value ? value : fallback;
}

struct GraphicsContextError {
    enum class Reason {
        GLFW_initialize,
        GLFW_windowCreate
    } 
    reason;

    int code = 0;
    std::string description;
};


GraphicsContextError fetchGraphicsContextError(GraphicsContextError::Reason reason) {
    const char* description = nullptr;

    GraphicsContextError error;

    error.reason = reason;
    error.code = glfwGetError(&description);
    error.description = value_or(description, "Unknown GLFW Error");

    return error;
}

template<typename T>
concept Renderable = requires(T &renderable, float frameTime, int w, int h) {
    // it must provide an update method
    renderable.update(frameTime);

    // it must provide a draw method with width and height parameters
    renderable.draw(w, h);
};

struct GLFWwindow_deleter {
    void operator()(GLFWwindow* w) const {
        if (w) {
            glfwDestroyWindow(w);
        }
    }
};

using GLFWwindowUniquePtr = std::unique_ptr<GLFWwindow, GLFWwindow_deleter>;

static bool GLFW_initialized = false;

static int GraphicsContext_count = 0;

//! setups the window and opengl context
class GraphicsContext {
public:
    static std::expected<GraphicsContext, GraphicsContextError> create(const std::string &title, int width = 640, int height = 480) {
        if (!GLFW_initialized) {
            if (!glfwInit()) {
                return std::unexpected(fetchGraphicsContextError(GraphicsContextError::Reason::GLFW_initialize));
            }

            GLFW_initialized = true;
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        GLFWwindowUniquePtr window{ glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr)};

        if (!window) {
            return std::unexpected(fetchGraphicsContextError(GraphicsContextError::Reason::GLFW_windowCreate));
        }

        glfwMakeContextCurrent(window.get());
        glazeLoadFunctions(glfwGetProcAddress);

        return GraphicsContext{std::move(window)};
    }

    template<Renderable RendererT>
    void mainLoop() {
        RendererT renderer;

        float lastTime = glfwGetTime();

        while (!glfwWindowShouldClose(window.get())) {
            const float current = glfwGetTime();
            const float frameTime = current - lastTime;

            lastTime = current;

            glfwPollEvents();

            int w, h;
            glfwGetFramebufferSize(window.get(), &w, &h);

            renderer.update(frameTime);

            renderer.draw(w, h);

            glfwSwapBuffers(window.get());
        }
    }

    ~GraphicsContext() {
        if (window && --GraphicsContext_count == 0) {
            glfwTerminate();
            GLFW_initialized = false;
        }
    }

    GraphicsContext(const GraphicsContext&) = delete;
    GraphicsContext& operator=(const GraphicsContext&) = delete;
    GraphicsContext(GraphicsContext&&) noexcept = default;
    GraphicsContext& operator=(GraphicsContext&&) noexcept = default;

protected:
    explicit GraphicsContext(GLFWwindowUniquePtr window) : window(std::move(window)) {
        gsl_Ensures(this->window);
        gsl_Ensures(GLFW_initialized);

        ++GraphicsContext_count;
    }

private:
    GLFWwindowUniquePtr window;
};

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
