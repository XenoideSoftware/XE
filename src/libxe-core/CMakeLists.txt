
set (target libxe-core)

add_subdirectory(libxe-base)
add_subdirectory(libxe-graphics)
add_subdirectory(libxe-input)
add_subdirectory(libxe-io)

add_library(${target} INTERFACE)

target_link_libraries(${target} PUBLIC libxe-base)
target_link_libraries(${target} PUBLIC libxe-graphics)
target_link_libraries(${target} PUBLIC libxe-input)
target_link_libraries(${target} PUBLIC libxe-io)
