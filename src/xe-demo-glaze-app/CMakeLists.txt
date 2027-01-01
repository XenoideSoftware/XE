
find_package(glfw3 REQUIRED)
find_package(glaze REQUIRED)
find_package(gsl-lite REQUIRED)

set (target xe-glaze-app)
set (sources src/xe-glaze-app-main.cpp src/GraphicsContext.h src/GraphicsContext.cpp)

add_executable(${target} ${sources})

target_include_directories(${target} PUBLIC src)
target_link_libraries(${target} PUBLIC gsl-lite::gsl-lite)
target_link_libraries(${target} PRIVATE glfw)
target_link_libraries(${target} PRIVATE glaze::raii glaze::gl xe::math xe::geometry xe::imgui xe::graphics)
