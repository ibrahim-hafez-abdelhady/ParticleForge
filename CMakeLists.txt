cmake_minimum_required(VERSION 3.16)
project(ParticleProject C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ParticleProject
    src/main.cpp
    src/Camera.cpp
    src/Shader.cpp
    src/ParticleSystem.cpp
    src/Scene.cpp
    src/Screenshot.cpp
    external/glad/src/gl.c
)

target_include_directories(ParticleProject PRIVATE
    src
    external/glad/include
)

if (WIN32)
    target_include_directories(ParticleProject PRIVATE external/glfw/include)
    if (MSVC)
        target_link_libraries(ParticleProject PRIVATE ${CMAKE_SOURCE_DIR}/external/glfw/lib-vc2022/glfw3.lib opengl32 user32 gdi32 shell32)
    else()
        target_link_libraries(ParticleProject PRIVATE ${CMAKE_SOURCE_DIR}/external/glfw/lib-mingw-w64/libglfw3.a opengl32 user32 gdi32 shell32)
    endif()
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GLFW REQUIRED glfw3)
    target_include_directories(ParticleProject PRIVATE ${GLFW_INCLUDE_DIRS})
    target_link_libraries(ParticleProject PRIVATE ${GLFW_LIBRARIES} GL dl pthread)
endif()

# Copy the shaders next to the executable after every build.
add_custom_command(TARGET ParticleProject POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:ParticleProject>/shaders)
