cmake_minimum_required(VERSION 3.20)
project(moonsuite C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

enable_testing()

add_compile_options(-Wall -Wextra -Werror)

# 4 isolated core static libraries (each with its own private include dirs)
file(GLOB_RECURSE MNA_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cores/moonacid/*.c")
add_library(mna_core STATIC ${MNA_SRCS})
target_include_directories(mna_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/cores/moonacid/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/cores/moonacid/dsp"
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/cores/moonacid/ui"
)
target_link_libraries(mna_core PUBLIC m)

file(GLOB_RECURSE MLF_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cores/moonlofi/*.c")
add_library(mlf_core STATIC ${MLF_SRCS})
target_include_directories(mlf_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/cores/moonlofi/include"
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/cores/moonlofi/dsp"
    "${CMAKE_CURRENT_SOURCE_DIR}/cores/moonlofi/ui"
)
target_link_libraries(mlf_core PUBLIC m)

file(GLOB_RECURSE MD_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cores/moondrum/*.c")
add_library(md_core STATIC ${MD_SRCS})
target_include_directories(md_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/cores/moondrum/include"
)
target_link_libraries(md_core PUBLIC m)

file(GLOB_RECURSE MHP_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cores/moonhop/*.c")
add_library(mhp_core STATIC ${MHP_SRCS})
target_include_directories(mhp_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/cores/moonhop/include"
)
target_link_libraries(mhp_core PUBLIC m)

add_library(ms_core STATIC
    core/ms_app.c
    core/ms_launcher.c
)
target_include_directories(ms_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/core/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/hal"
)
target_link_libraries(ms_core PUBLIC mna_core mlf_core md_core mhp_core)

add_executable(test_moonsuite tests/test_moonsuite.c)
target_link_libraries(test_moonsuite PRIVATE ms_core)
add_test(NAME test_moonsuite COMMAND test_moonsuite)
