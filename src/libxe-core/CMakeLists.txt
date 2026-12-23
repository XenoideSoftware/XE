
find_package(fmt CONFIG REQUIRED)

set (target "xe-core")

set (headers 
	"include/xe/Predef.h"
	"include/xe/Buffer.h"
	"include/xe/Span.h"
	"include/xe/DataType.h"
	"include/xe/Version.h"
	"include/xe/Timer.h"
	"include/xe/FPSCounter.h"
	"include/xe/FileUtil.h"
	"include/xe/Logger.h"
	"include/xe/FPSCounter.h"
	"include/xe/MessageBus.h" 
)


set (sources
	"src/Buffer.cpp"
    "src/DataType.cpp"
	"src/Version.cpp"
	"src/Timer.cpp"
	"src/FPSCounter.cpp"
	"src/FileUtil.cpp"
	"src/Logger.cpp"
	"src/FPSCounter.cpp"
	"src/MessageBus.cpp"
)

add_library (${target} ${headers} ${sources})
add_library(xe::core ALIAS ${target})

if (XE_ENABLE_PCH)
	target_precompile_headers(${target} PRIVATE ${headers})
endif()

target_include_directories(${target} PUBLIC "include")
target_link_libraries(${target}
		PUBLIC xe::math
		
		PUBLIC fmt::fmt
)

if (XE_ENABLE_TEST)
	add_subdirectory(test)
endif()
