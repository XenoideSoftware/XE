
find_package(fmt CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glaze CONFIG REQUIRED)

set (target "xe-graphics-gl")

set (headers
	"include/xe/graphics/gl/GL.h"
	"include/xe/graphics/gl/GraphicsDeviceGL.h"
	"include/xe/graphics/gl/SubsetGL.h"
	"include/xe/graphics/gl/Conversion.h"
	"include/xe/graphics/gl/UtilGL.h"
	"include/xe/graphics/gl/TextureRepository.h"
	"include/xe/graphics/gl/Renderer.h"
	"include/xe/graphics/gl/RendererGL.h"
	"include/xe/graphics/gl/Types.h"
)

set (sources
	"src/GraphicsDeviceGL.cpp"
	"src/SubsetGL.cpp"
	"src/Conversion.cpp"
	"src/UtilGL.cpp"
	"src/Renderer.cpp"
	"src/TextureRepository.cpp"
	"src/RendererGL.cpp"
)

add_library (${target} ${headers} ${sources})
add_library(xe::graphics-gl ALIAS ${target})

if (XE_ENABLE_PCH)
	target_precompile_headers (${target} PRIVATE ${headers})
endif()

target_include_directories (${target} PUBLIC "include")
target_link_libraries (${target}
	PUBLIC xe::core
	PUBLIC xe::graphics
	PUBLIC glaze::gl
	
	PUBLIC fmt::fmt
	PUBLIC glfw
)
