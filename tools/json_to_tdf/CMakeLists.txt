cmake_minimum_required(VERSION 3.16)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(ce_json_to_tdf LANGUAGES CXX)

find_package(nlohmann_json CONFIG REQUIRED)

add_executable(ce_json_to_tdf ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)

target_link_libraries(
    ce_json_to_tdf 
    PRIVATE 
    nlohmann_json::nlohmann_json
    ce_common
)