cmake_minimum_required(VERSION 3.10)
project(zenos)

set(CMAKE_CXX_STANDARD 17)

set(OpenGL_GL_PREFERENCE GLVND)
find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

# Include folder header (.h)
include_directories(include ${OPENGL_INCLUDE_DIRS} ${GLUT_INCLUDE_DIRS})

# Compile semua file source (.cpp)
add_executable(zenos 
    src/main.cpp 
    src/physics.cpp 
    src/renderer.cpp
)

target_link_libraries(zenos ${OPENGL_LIBRARIES} ${GLUT_LIBRARIES})