
set (target xe-input)

set (headers 
    "include/xe/input/InputManager.h"
    "include/xe/input/DeviceStatus.h")

set (sources 
	"src/DeviceStatus.cpp"
    "src/InputManager.cpp")

add_library(${target} ${headers} ${sources})

target_include_directories(${target} PUBLIC include)

target_link_libraries(${target} PUBLIC xe::math)
