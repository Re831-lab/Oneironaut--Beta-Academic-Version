cmake_minimum_required(VERSION 3.20)
project(Oneironaut CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# vcpkg toolchain
if(WIN32)
    set(CMAKE_TOOLCHAIN_FILE "C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake"
            CACHE STRING "Vcpkg toolchain file")
endif()

find_package(GLEW REQUIRED)
find_package(OpenGL REQUIRED)

# مسارات vcpkg (Debug)
set(VCPKG_LIB_DIR "C:/dev/vcpkg/installed/x64-windows/debug/lib")
set(VCPKG_BIN_DIR "C:/dev/vcpkg/installed/x64-windows/debug/bin")

add_executable(Oneironaut src/main.cpp
        src/texture.cpp
        src/game.cpp
        src/hud.cpp
        src/levels.cpp
        src/player.cpp
        src/render.cpp
        src/world.cpp)

target_link_libraries(Oneironaut PRIVATE
        GLEW::GLEW
        OpenGL::GL
        OpenGL::GLU
        "${VCPKG_LIB_DIR}/DevIL.lib"
        "${VCPKG_LIB_DIR}/ILU.lib"
        "${VCPKG_LIB_DIR}/ILUT.lib"
        "${VCPKG_LIB_DIR}/freeglutd.lib"
)

# نسخ الـ DLLs تلقائياً بعد البناء
add_custom_command(TARGET Oneironaut POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${VCPKG_BIN_DIR}"
        "$<TARGET_FILE_DIR:Oneironaut>"
        COMMENT "Copying vcpkg DLLs next to Oneironaut.exe"
)