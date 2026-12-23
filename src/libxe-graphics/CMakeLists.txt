
find_package(fmt CONFIG REQUIRED)
find_package(glaze CONFIG REQUIRED)

set (target "xe-graphics")


set (headers
	"include/xe/graphics/GraphicsContext.h"
	"include/xe/graphics/GraphicsDevice.h"
	"include/xe/graphics/GraphicsDeviceFactory.h"
	"include/xe/graphics/GraphicsManager.h"
	"include/xe/graphics/IWindow.h"
	"include/xe/graphics/BufferDescriptor.h"
	"include/xe/graphics/Subset.h"
	"include/xe/graphics/Texture.h"
	"include/xe/graphics/PixelFormat.h"
	"include/xe/graphics/Shader.h"
	"include/xe/graphics/Program.h"
	"include/xe/graphics/Vertex.h"
	"include/xe/graphics/VertexLayout.h"
	"include/xe/graphics/VertexFormat.h"
	"include/xe/graphics/Uniform.h"
	"include/xe/graphics/ImageImpl.h"
	"include/xe/graphics/Image.h"
	"include/xe/graphics/ImageLoader.h"
	"include/xe/graphics/Material.h"
	"include/xe/graphics/Viewport.h"

	# xe/graphics/
	"include/xe/graphics/RenderBackend.h"
	"include/xe/graphics/types.h"
)

set (sources
	# xe/graphics/ implementations
	"src/GraphicsContext.cpp"
	"src/GraphicsDevice.cpp"
	"src/GraphicsDeviceFactory.cpp"
	"src/GraphicsManager.cpp"
	"src/IWindow.cpp"
	"src/Subset.cpp"
	"src/Texture.cpp"
	"src/PixelFormat.cpp"
	"src/Shader.cpp"
	"src/Program.cpp"
	"src/ImageImpl.cpp"
	"src/Image.cpp"
	"src/ImageLoader.cpp"
	"src/Material.cpp"

	# xe/graphics/ implementations
	"src/RenderBackend.cpp"
)

add_library (${target} ${headers} ${sources})
add_library(xe::graphics ALIAS ${target})

if (XE_ENABLE_PCH)
	target_precompile_headers (${target} PRIVATE ${headers})
endif()

target_include_directories (${target} PUBLIC "include")
target_link_libraries (${target}
	PUBLIC xe::core
	PUBLIC glaze::gl
	
	PUBLIC fmt::fmt
)
