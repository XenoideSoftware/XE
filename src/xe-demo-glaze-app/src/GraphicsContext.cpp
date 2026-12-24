
#include "GraphicsContext.h"

#include <gsl/gsl-lite.hpp>

GraphicsError fetchGraphicsError(GraphicsError::Reason reason) {
    const char* description = nullptr;

    GraphicsError error;

    error.reason = reason;
    error.code = glfwGetError(&description);
    error.description = value_or(description, "Unknown GLFW Error");

    return error;
}


static bool GLFW_initialized = false;

static int GraphicsContext_count = 0;

std::expected<GraphicsContext, GraphicsError> GraphicsContext::create(const std::string& title, int width, int height) {
    if (!GLFW_initialized) {
        if (!glfwInit()) {
            return std::unexpected(fetchGraphicsError(GraphicsError::Reason::GLFW_initialize));
        }

        GLFW_initialized = true;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindowUniquePtr window{ glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr) };

    if (!window) {
        return std::unexpected(fetchGraphicsError(GraphicsError::Reason::GLFW_windowCreate));
    }

    glfwMakeContextCurrent(window.get());
    glazeLoadFunctions(glfwGetProcAddress);

    return GraphicsContext{ std::move(window) };
}

GraphicsContext::GraphicsContext(GLFWwindowUniquePtr window) : window(std::move(window)) {
    gsl_Ensures(this->window);
    gsl_Ensures(GLFW_initialized);

    ++GraphicsContext_count;
}


GraphicsContext::~GraphicsContext() {
    if (window && --GraphicsContext_count == 0) {
        glfwTerminate();
        GLFW_initialized = false;
    }
}
