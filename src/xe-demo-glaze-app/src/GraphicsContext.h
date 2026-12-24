#pragma once 

#include <string>
#include <memory>
#include <expected>
#include <concepts>

#include <glaze/gl.hpp>
#include <glaze/raii.hpp>
#include <GLFW/glfw3.h>

template<typename T, typename U>
const T* value_or(const T* value, const U* fallback) {
    return value ? value : fallback;
}

struct GraphicsError {
    enum class Reason {
        GLFW_initialize,
        GLFW_windowCreate
    }
    reason;

    int code = 0;
    std::string description;
};


GraphicsError fetchGraphicsError(GraphicsError::Reason reason);

template<typename T>
concept Renderable = requires(T & renderable, float frameTime, int w, int h) {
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

//! setups the window and opengl context
class GraphicsContext {
public:
    static std::expected<GraphicsContext, GraphicsError> create(const std::string& title, int width = 640, int height = 480);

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

    ~GraphicsContext();

    GraphicsContext(const GraphicsContext&) = delete;
    GraphicsContext& operator=(const GraphicsContext&) = delete;
    GraphicsContext(GraphicsContext&&) noexcept = default;
    GraphicsContext& operator=(GraphicsContext&&) noexcept = default;

protected:
    explicit GraphicsContext(GLFWwindowUniquePtr window);

private:
    GLFWwindowUniquePtr window;
};
