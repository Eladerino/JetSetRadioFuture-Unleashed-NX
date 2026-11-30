# tools/dk_bake -- off-console bake + byte-compare for dk_shaders.pak.
#
# Host build of the console's own shader pipeline (src/nv2a_dk/dk_gen.c,
# which carries dk_shadergen.c, and src/nv2a_dk/dk_xbe_scan.c) with uam
# (src/third_party/uam) linked in as a library, exactly as the console
# links it. The stamp is computed by the same recipe as
# src/nv2a_dk/CMakeLists.txt (SHA-1s of dk_gen_files.txt, in order), so a
# pack this tool bakes carries the stamp the console's NRO expects -- a
# pack with another stamp is rebuilt anew on first start.
#
# Builds with nothing but a host C/C++ toolchain (cmake + make + cc/c++):
#   tools/dk_bake/build-host.sh
# which leaves the tool at tools/dk_bake/build/dk_bake.
cmake_minimum_required(VERSION 3.20)
project(dk_bake C CXX)

set(JSRF_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)

# The shader pack's stamp (nv2a_dk_pack.h): a hash of the generators'
# sources, so a pack made by older ones is built anew. Same recipe as the
# console build -- the two stamps must agree, or the console rejects the
# baked pack.
file(STRINGS ${JSRF_ROOT}/src/nv2a_dk/dk_gen_files.txt _dk_gen_lines)
set(_dk_gen_all "")
foreach(_f IN LISTS _dk_gen_lines)
    if(_f STREQUAL "" OR _f MATCHES "^#")
        continue()
    endif()
    file(SHA1 ${JSRF_ROOT}/src/nv2a_dk/${_f} _h)
    string(APPEND _dk_gen_all "${_h}")
endforeach()
string(SHA1 _dk_gen_all "${_dk_gen_all}")
string(SUBSTRING "${_dk_gen_all}" 0 16 DK_GEN_STAMP)
message(STATUS "dk_bake: generator stamp ${DK_GEN_STAMP}")

add_subdirectory(${JSRF_ROOT}/src/third_party/uam ${CMAKE_BINARY_DIR}/uam)

add_executable(dk_bake dk_bake.c
    ${JSRF_ROOT}/src/nv2a_dk/dk_gen.c
    ${JSRF_ROOT}/src/nv2a_dk/dk_xbe_scan.c)
target_include_directories(dk_bake PRIVATE
    ${JSRF_ROOT}/src/nv2a_dk
    ${JSRF_ROOT}/src/third_party/uam/source)
target_compile_definitions(dk_bake PRIVATE DK_GEN_STAMP=0x${DK_GEN_STAMP}ull)
target_link_libraries(dk_bake PRIVATE uam)
