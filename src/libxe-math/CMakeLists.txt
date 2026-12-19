
set (target "xe-math")

set (headers
    "include/xe/math/Common.h"
    "include/xe/math/Vector.h"
    "include/xe/math/Matrix.h"
    "include/xe/math/Quaternion.h"
    "include/xe/math/Boundary.h"
    "include/xe/math/Box.h"
    "include/xe/math/Plane.h"
    "include/xe/math/Ray.h"
    "include/xe/math/Rect.h"
    "include/xe/math/Sphere.h"
    "include/xe/math/Triangle.h"
    "include/xe/math/Ellipsoid.h"
    "include/xe/math/Rotation.h"
    "include/xe/math/Range.h"
    "include/xe/math/Boundary.h"
    "include/xe/math/VectorExpr.h")

set (sources
        src/Quaternion.cpp
        src/Vector.cpp
        src/Matrix.cpp
        src/Box.cpp
        src/Plane.cpp
        src/Range.cpp
        src/Ray.cpp
        src/Rect.cpp
        src/Ellipsoid.cpp
        src/Sphere.cpp
        src/Triangle.cpp)

add_library (${target} ${headers} ${sources})
add_library(xe::math ALIAS ${target})

if (XE_ENABLE_PCH)
    target_precompile_headers(${target} PRIVATE ${headers})
endif()

target_include_directories(${target} PUBLIC "include")
target_link_libraries(${target} )

if (XE_ENABLE_TEST)
	add_subdirectory(test)
endif()
