cmake_minimum_required(VERSION 3.16)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(ce_griller LANGUAGES CXX)

find_package(yaml-cpp CONFIG REQUIRED)

if(WIN32)
    set(PLATFORM_DIR windows)
elseif(APPLE)
    set(PLATFORM_DIR macos)
elseif(UNIX)
    set(PLATFORM_DIR linux)
else()
    message(FATAL_ERROR "Unsupported platform")
endif()

file(GLOB_RECURSE PLATFORM_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/source/platforms/${PLATFORM_DIR}/*.cpp"
)

add_executable(ce_griller
    ${CMAKE_CURRENT_SOURCE_DIR}/source/main.cpp
    ${PLATFORM_SOURCES}
)

target_include_directories(ce_griller PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../runtime/include/ce_runtime/common/misc
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../common/include
)

target_link_libraries(ce_griller PRIVATE
    yaml-cpp::yaml-cpp
    ce_cli
)

# Runs on every build, so template and recipe edits are picked up.
add_custom_target(ce_griller_data ALL
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/templates"
        "$<TARGET_FILE_DIR:ce_griller>/templates"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/build_recipes"
        "$<TARGET_FILE_DIR:ce_griller>/build_recipes"
    VERBATIM
)
add_dependencies(ce_griller_data ce_griller)
