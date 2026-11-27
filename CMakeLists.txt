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
    GIT_TAG 2.11.2
    GIT_SHALLOW ON
    FIND_PACKAGE_ARGS 2.11.2
)

FetchContent_MakeAvailable(htcw_gfx)

add_executable(gfx2_test 
    src/main.cpp
)
# if(MSVC)
#   target_compile_options(gfx2_test PRIVATE /W4 /WX)
# else()
#   target_compile_options(gfx2_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
# endif()
target_link_libraries(gfx2_test htcw_gfx)
target_include_directories(gfx2_test PUBLIC
    "${PROJECT_SOURCE_DIR}"
    "${PROJECT_BINARY_DIR}"
    "${PROJECT_SOURCE_DIR}/include"
    "${PROJECT_SOURCE_DIR}/src"
  )
