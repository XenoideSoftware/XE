#pragma once 

#include <string>
#include <memory>
#include <expected>
#include <concepts>
#include <map>

#include <glaze/gl.hpp>
#include <glaze/raii.hpp>
#include <GLFW/glfw3.h>
#include <gsl/gsl-lite.hpp>


enum ActionFlags {
    None = 0x0000,
    CameraMoveForward = 0x0001,
    CameraMoveBackward = 0x0002,
    CameraTurnLeft = 0x0004,
    CameraTurnRight = 0x0008,
    CameraStepLeft = 0x0010,
    CameraStepRight = 0x0020,
    CameraZoomIn = 0x0040,
    CameraZoomOut = 0x0080,
};

inline bool isActivated(const ActionFlags& value, const ActionFlags& flag) {
    return value & flag;
}

inline void activate(ActionFlags& value, const ActionFlags& flag) {
    using Underlying = int;

    auto v = static_cast<Underlying>(value);
    auto f = static_cast<Underlying>(flag);

    value = static_cast<ActionFlags>(v | f);
}

inline void deactivate(ActionFlags& value, const ActionFlags& flag) {
    using Underlying = int;

    auto v = static_cast<Underlying>(value);
    auto f = static_cast<Underlying>(flag);

    value = static_cast<ActionFlags>(v & ~f);
}

struct InputToActionMapper {
    ActionFlags flags = None;

    GLFWwindow* window = nullptr;

    std::map<int, ActionFlags> keyActionMapping;

    explicit InputToActionMapper(gsl::not_null<GLFWwindow*> window) : window(window) {
        keyActionMapping = {
            { GLFW_KEY_W, CameraMoveForward },
            { GLFW_KEY_S, CameraMoveBackward },
            { GLFW_KEY_A, CameraTurnLeft},
            { GLFW_KEY_D, CameraTurnRight },
            { GLFW_KEY_COMMA, CameraStepLeft },
            { GLFW_KEY_PERIOD, CameraStepRight },
            { GLFW_KEY_I, CameraZoomIn },
            { GLFW_KEY_O, CameraZoomOut },
        };
    }

    void update() {
        for (const auto& [key, action] : keyActionMapping) {
            int state = 0;
            switch (state = glfwGetKey(window, key)) {
            case GLFW_PRESS: activate(flags, action); break;
            case GLFW_RELEASE: deactivate(flags, action); break;
            }
        }
    }
};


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
concept Renderable = requires(T & renderable, float frameTime, ActionFlags flags, int w, int h) {
    // it must provide an update method
    renderable.update(frameTime, flags);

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
        InputToActionMapper inputMapper{ gsl::make_not_null(window.get()) };

        RendererT renderer;

        float lastTime = glfwGetTime();

        while (!glfwWindowShouldClose(window.get())) {
            const float current = glfwGetTime();
            const float frameTime = current - lastTime;

            lastTime = current;

            glfwPollEvents();
            inputMapper.update();

            int w, h;
            glfwGetFramebufferSize(window.get(), &w, &h);

            renderer.update(frameTime, inputMapper.flags);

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
