
find_package(fmt CONFIG REQUIRED)

set (target "xe-core")

set (headers 
	"include/xe/XE.h"
	"include/xe/Predef.h"
	"include/xe/Buffer.h"
	"include/xe/Span.h"
	"include/xe/DataType.h"
	"include/xe/Core.h"
	"include/xe/Timer.h"
	"include/xe/FPSCounter.h"
	"include/xe/FileUtil.h"
	"include/xe/Logger.h"
	"include/xe/FPSCounter.h"
	"include/xe/BasicApplication.h"
	"include/xe/MessageBus.h" 
)


set (sources
	"src/Buffer.cpp"
    "src/DataType.cpp"
	"src/Core.cpp"
	"src/Timer.cpp"
	"src/FPSCounter.cpp"
	"src/FileUtil.cpp"
	"src/Logger.cpp"
	"src/FPSCounter.cpp"
	"src/BasicApplication.cpp"
	"src/MessageBus.cpp"
)

add_library (${target} ${sources})
add_library(xe::core ALIAS ${target})

if (XE_ENABLE_PCH)
	target_precompile_headers(${target} PRIVATE ${headers})
endif()

target_include_directories(${target} PUBLIC "src")
target_link_libraries(${target}
		PUBLIC xe::math
		
		PUBLIC fmt::fmt
)

if (XE_ENABLE_TEST)
	add_subdirectory(test)
endif()
