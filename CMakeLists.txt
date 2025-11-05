cmake_minimum_required(VERSION 3.10)
project(Gravity_Visualizer)

set(CMAKE_CXX_STANDARD 17)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)

add_executable(Gravity_Visualizer main.cpp)
target_link_libraries(Gravity_Visualizer PRIVATE OpenGL::GL GLEW::GLEW glfw)
