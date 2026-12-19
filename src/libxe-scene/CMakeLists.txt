
set (target "xe-scene")

set (headers
	"include/xe/scene/Projection.h"
	"include/xe/scene/Trackball.h"
    "include/xe/scene/VirtualSphere.h"
)

set (sources
	"src/Trackball.cpp"
	"src/VirtualSphere.cpp"
)

add_library(${target} ${sources})
add_library(xe::scene ALIAS ${target})

target_include_directories(${target} PUBLIC "src")
target_link_libraries(${target} PUBLIC xe::core )

if (XE_ENABLE_TEST)
	add_subdirectory(test)
endif()
