
set (target xe-input)

set (headers 
	"include/xe/io/FileStream.h"
    "include/xe/io/FileStreamSource.h"
    "include/xe/io/MemoryStream.h"
    "include/xe/io/Stream.h"
    "include/xe/io/StreamSource.h")

set (sources 
	"src/FileStream.cpp"
	"src/FileStreamSource.cpp"
	"src/MemoryStream.cpp"
	"src/Stream.cpp"
	"src/StreamSource.cpp")

add_library(${target} ${headers} ${sources})

target_include_directories(${target} PUBLIC include)
