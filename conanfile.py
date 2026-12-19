from conan import ConanFile
from conan.tools.cmake import CMakeToolchain, CMake, cmake_layout, CMakeDeps
from conan.tools.files import copy

import os

class xeRecipe(ConanFile):
    name = "xe"
    version = "0.0.0"
    package_type = "application"

    license = "MIT"
    description = "Game engine for C++ development"    
    settings = "os", "compiler", "build_type", "arch"

    options = {
        "with_tests": [True, False],
        "with_renderer_gl": [True, False],
        "with_renderer_vk": [True, False],
        "with_tool_ktxc": [True, False],
        "with_tool_gltfc": [True, False],
        "with_tool_gltfv": [True, False],
    }

    default_options = {
        "with_tests": True,
        "with_renderer_gl": True,
        "with_renderer_vk": False,
        "with_tool_ktxc": True,
        "with_tool_gltfc": True,
        "with_tool_gltfv": True,
    }

    # Sources are located in the same place as this recipe, copy them to the recipe
    exports_sources = "CMakeLists.txt", "src/*"

    def layout(self):
        cmake_layout(self)

    def _require_cli(self):
        # Add here additional options that might build a custom CLI tool
        return self.options.get_safe("with_tool_ktxc") or self.options.get_safe("with_tool_gltfc")

    def requirements(self):
        # required by all
        if self.options.with_tests:
            self.requires("catch2/3.14.0")

        if self._require_cli():
            self.requires("cxxopts/3.3.1")

        self.requires("fmt/[>=11 <12]")
        self.requires("gsl-lite/1.1.0")

        if self.options.get_safe("with_renderer_vk"):
            self.requires("vulkan-loader/1.4.313.0")

        if self.options.get_safe("with_renderer_gl"):
            self.requires("glfw/3.4")
            self.requires("glazed/1.0.0", options={"language": "both", "apis": "gl:4.6,gles2:3.2,gl_compat:2.1"})

        if self.options.get_safe("with_tool_ktxc"):
            # BinomialLLC/basis_universal
            # TODO: Implement a custom C++ ktx2 serializer / deserializer
            self.requires("devil/1.8.0")

        if self.options.get_safe("with_tool_gltfc"):
            # disabling 3mf for assimp: it pulls kuba-zip/0.3.0, which doesn't compile
            self.requires("assimp/6.0.5", options = {"with_3mf_exporter": False})
            self.requires("cgltf/1.13")

        if self.options.get_safe("with_tool_gltfv"):
            self.requires("imgui/1.92.2b")
            self.requires("sdl/2.32.10")

    def _enumerate_imgui_backends(self):
        # TODO: Check specific package versions to pick correct imgui backend version

        if "imgui" not in self.dependencies:
            return []

        backends = []

        if "glazed" in self.dependencies:
            backends.append("opengl3")

        if "glfw" in self.dependencies:
            backends.append("glfw")

        if "sdl" in self.dependencies:
            backends.append("sdl2")

        return backends

    def generate(self):
        deps = CMakeDeps(self)
        deps.generate()

        tc = CMakeToolchain(self)
        tc.variables["XE_BUILD_VERSION"] = self.version
        tc.variables["XE_ENABLE_TESTING"] = "ON" if self.options.with_tests else "OFF"
        tc.variables["XE_ENABLE_TOOL_KTXC"] = "ON" if self.options.get_safe("with_tool_ktxc") else "OFF"
        tc.variables["XE_ENABLE_TOOL_GLTFC"] = "ON" if self.options.get_safe("with_tool_gltfc") else "OFF"
        tc.variables["XE_ENABLE_TOOL_GLTFV"] = "ON" if self.options.get_safe("with_tool_gltfv") else "OFF"

        # populate imgui backends
        imgui_backends = self._enumerate_imgui_backends()
        if len(imgui_backends) > 0:
            package_folder = self.dependencies["imgui"].package_folder
            bindings_folder_src = os.path.join(package_folder, "res", "bindings")
            bindings_folder_dest = os.path.join(self.source_folder, "src", "libxe-imgui", "src", "xe", "imgui")

            for backend in imgui_backends:
                copy(self, f"imgui_impl_{backend}*", bindings_folder_src, bindings_folder_dest)

            tc.variables["XE_IMGUI_BACKENDS"] = ";".join(imgui_backends)

        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()
