cmake_minimum_required(VERSION 3.24)

project(gfx2_test VERSION 1.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_STATIC_LIBRARY_PREFIX "")
set(CMAKE_SHARED_LIBRARY_PREFIX "")

#add_compile_definitions(gfx2_test PUBLIC HTCW_GFX_NO_SWAP)

include(FetchContent)
FetchContent_Declare(htcw_gfx
    GIT_REPOSITORY https://github.com/codewitch-honey-crisis/gfx.git
    GIT_TAG 2.2.8
    GIT_SHALLOW ON
    FIND_PACKAGE_ARGS 2.2.8
)

FetchContent_MakeAvailable(htcw_gfx)

add_executable(gfx2_test 
    src/main.cpp
)
target_link_libraries(gfx2_test htcw_bits htcw_io htcw_ml htcw_data htcw_gfx)
target_include_directories(gfx2_test PUBLIC
    "${PROJECT_SOURCE_DIR}"
    "${PROJECT_BINARY_DIR}"
    "${PROJECT_SOURCE_DIR}/include"
    "${PROJECT_SOURCE_DIR}/src"
  )
