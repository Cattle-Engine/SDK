cmake_minimum_required(VERSION 3.16)

project(ce_bspc VERSION 1.0.0 LANGUAGES CXX)

find_package(glm CONFIG REQUIRED)
find_package(Threads REQUIRED)
find_package(yaml-cpp REQUIRED)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE CE_BSPC_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp"
)

# main.cpp belongs to the executable only; everything else is the library so
# the executable and the tests share one compiled copy of the code.
set(CE_BSPC_LIB_SOURCES ${CE_BSPC_SOURCES})
list(FILTER CE_BSPC_LIB_SOURCES EXCLUDE REGEX "/source/main\\.cpp$")

add_library(ce_bspc_lib STATIC ${CE_BSPC_LIB_SOURCES})

target_link_libraries(ce_bspc_lib
    PUBLIC
        glm::glm
        ce_common
        Threads::Threads
        yaml-cpp::yaml-cpp
)

target_include_directories(ce_bspc_lib
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

add_executable(ce_bspc "${CMAKE_CURRENT_SOURCE_DIR}/source/main.cpp")
target_link_libraries(ce_bspc PRIVATE ce_bspc_lib)

# Standalone brush split / BSP test executable
file(GLOB_RECURSE CE_BSPC_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp"
)

add_executable(ce_bspc_test ${CE_BSPC_TEST_SOURCES})
target_link_libraries(ce_bspc_test PRIVATE ce_bspc_lib)

# Register the test with CTest
enable_testing()
add_test(NAME ce_bspc_test COMMAND ce_bspc_test)
