
add_subdirectory ("libxe-base")
add_subdirectory ("libxe-graphics")
add_subdirectory ("libxe-input")
add_subdirectory ("libxe-io")
add_subdirectory ("libxe-math")
add_subdirectory ("libxe-scene")
add_subdirectory ("libxe-geometry")
add_subdirectory ("libxe-mesh")
add_subdirectory ("libxe-graphics")
add_subdirectory ("libxe-imgui")

if (XE_ENABLE_PLUGIN_PNG)
    add_subdirectory("libxe-graphics-png")
endif ()

if (XE_ENABLE_PLUGIN_DEVIL)
    add_subdirectory ("libxe-graphics-il")
endif ()

if (XE_ENABLE_PLUGIN_GL_GLFW)
    add_subdirectory("libxe-core-platform-glfw")
endif()

if (XE_ENABLE_PLUGIN_GL_GLFW)
    add_subdirectory ("libxe-graphics-gl")
    add_subdirectory ("libxe-graphics-gl3")
endif()

if (XE_ENABLE_TESTING)
    add_subdirectory ("libxe-core-test")
    add_subdirectory ("libxe-geometry-test")
    add_subdirectory ("libxe-graphics-gl-test")
    add_subdirectory ("libxe-math-test")
    add_subdirectory ("libxe-scene-test")
endif()

if (XE_ENABLE_TOOL_GLTFV)
    add_subdirectory ("xe-gltf-view")
endif()

if (XE_ENABLE_TOOL_GLTFC)
    add_subdirectory ("xe-gltfc")
endif()

if (XE_ENABLE_TOOL_KTXC)
    add_subdirectory ("xe-ktxc")
endif()


if (XE_ENABLE_PLUGIN_D3D11)
    add_subdirectory(d3d11-app-poc)
endif()

if (XE_ENABLE_PLUGIN_VULKAN)
  add_subdirectory(vulkan-app-poc)
endif()

add_subdirectory(xe-glaze-app)  
add_subdirectory(xe-render-core-3d-app)
add_subdirectory(xe-render-core-app)