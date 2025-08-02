cmake_minimum_required(VERSION 3.10)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


# Use vcpkg toolchain (this lets vcpkg manage AWS SDK, OpenCV, etc.)
set(CMAKE_TOOLCHAIN_FILE "{CMAKE_SOURCE_DIR}./vcpkg/scripts/buildsystems/vcpkg.cmake"
    CACHE STRING "Vcpkg toolchain file")

set(VCPKG_TARGET_TRIPLET "x64-windows")

project(Video_ASCII)

# ---------- ASIO (header-only) ----------
add_library(asio::asio INTERFACE IMPORTED GLOBAL)
target_include_directories(asio::asio INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/extern/asio/asio/include)

# ---------- Crow (header-only) ----------
add_subdirectory(extern/crow)
add_library(crow_project INTERFACE)
target_link_libraries(crow_project INTERFACE Crow::Crow asio::asio)

# ---------- OpenCV ----------
find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

find_package(aws-cpp-sdk-core REQUIRED)
find_package(aws-cpp-sdk-s3 REQUIRED)

# ---------- Executable ----------
add_executable(exe main.cpp)


# ---------- AWS SDK ----------
# This line ensures CMake looks for AWS SDK in vcpkg's installed share/ path
# find_package(AWSSDK REQUIRED COMPONENTS s3 core)


target_link_libraries(exe PRIVATE
    crow_project
    ${OpenCV_LIBS}
    aws-cpp-sdk-core
    aws-cpp-sdk-s3
)
