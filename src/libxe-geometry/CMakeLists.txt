
set (target xe-geometry)

set (headers
    "include/xe/geometry/Common.h"
    "include/xe/geometry/EllipsoidGenerator.h"
    "include/xe/geometry/PlaneGenerator.h"
)

set (sources
    "src/EllipsoidGenerator.cpp"
    "src/PlaneGenerator.cpp"
)

add_library(${target} ${headers} ${sources})
add_library(xe::geometry ALIAS ${target})

target_include_directories(${target} PUBLIC "include")
target_link_libraries(${target} PRIVATE xe::core )

if (XE_ENABLE_TEST)
	add_subdirectory(test)
endif()

