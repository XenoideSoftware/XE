
set (target xe-input)

set (headers 
    "include/xe/input/InputManager.h"
    "include/xe/input/DeviceStatus.h")

set (sources 
	"src/input/DeviceStatus.cpp"
    "src/input/InputManager.cpp")

add_library(${target} ${headers} ${sources})

target_include_directories(${target} PUBLIC include)
