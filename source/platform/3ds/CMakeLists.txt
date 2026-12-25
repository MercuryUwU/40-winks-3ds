# 40 Winks for the Nintendo 3DS (rt64-3ds).
cmake_minimum_required(VERSION 3.20)
project(Winks3DS LANGUAGES C CXX ASM)

set(G_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")
set(G_GEN "${G_ROOT}/build")
set(RT64_3DS_DIR "${G_ROOT}/lib/rt64-3ds" CACHE PATH "rt64-3ds checkout")
set(RT64_3DS_NMR_DIR "${G_ROOT}/lib/N64ModernRuntime")
add_subdirectory("${RT64_3DS_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/rt64-3ds")

option(WINKS_TEST_WARP "Test build: visit the levels listed in sdmc:/3ds/40Winks/warp.txt" OFF)
if(WINKS_TEST_WARP)
    add_compile_definitions(WINKS_TEST_WARP)
endif()

file(GLOB FUNC_SOURCES CONFIGURE_DEPENDS "${G_GEN}/RecompiledFuncs/*.c")
add_library(RecompiledFuncs STATIC ${FUNC_SOURCES})
target_include_directories(RecompiledFuncs PRIVATE
    "${G_GEN}/RecompiledFuncs" "${CMAKE_CURRENT_LIST_DIR}" "${G_ROOT}/include"
    "${RT64_3DS_NMR_DIR}/N64Recomp/include" "${RT64_3DS_NMR_DIR}/ultramodern/include" "${RT64_3DS_NMR_DIR}/librecomp/include")
target_compile_options(RecompiledFuncs PRIVATE
    -O2 -fno-strict-aliasing -w -Wno-implicit-function-declaration -Wno-error=implicit-function-declaration
    # The runtime ends game threads with an exception; recompiled frames need unwind tables.
    -fexceptions -funwind-tables
    "SHELL:-include ${G_ROOT}/common/winks_host_protos.h"
    # preempt_checks.sh's checks at each function's start.
    "SHELL:-include ${RT64_3DS_DIR}/include/rt64_3ds_preempt.h")

add_executable(Winks3DS
    main_3ds.cpp
    "${G_ROOT}/common/recomp_api.cpp"
    "${G_ROOT}/common/spin_wait.cpp"
    "${G_ROOT}/common/controller_pak.cpp"
    "${G_ROOT}/common/overlays.cpp"
    "${G_ROOT}/common/test_warp.cpp"
    "${G_GEN}/rsp/aspMain.cpp"
)
target_include_directories(Winks3DS PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}" "${G_ROOT}/include" "${G_GEN}/RecompiledFuncs" "${G_GEN}/recomp-input"
    "${RT64_3DS_NMR_DIR}/N64Recomp/include" "${RT64_3DS_NMR_DIR}/thirdparty")
target_compile_options(Winks3DS PRIVATE -O2 -Wno-unused-parameter)
set_source_files_properties("${G_GEN}/rsp/aspMain.cpp" PROPERTIES COMPILE_OPTIONS "-O3;-fno-strict-aliasing")
target_link_libraries(Winks3DS PRIVATE
    recomp_3ds rt64_3ds RecompiledFuncs ultramodern librecomp citro3d ctru m)
target_link_options(Winks3DS PRIVATE "-Wl,-Map,${CMAKE_CURRENT_BINARY_DIR}/Winks3DS.map")

set(G_VERSION "v0.4")
set(G_TITLE "40 Winks")
set(G_DESCRIPTION "40 Winks for 3DS ${G_VERSION} - native port")
add_3dsx(Winks3DS TITLE "${G_TITLE}" DESCRIPTION "${G_DESCRIPTION}"
         ICON "${CMAKE_CURRENT_LIST_DIR}/icon.png")
include("${RT64_3DS_DIR}/cmake/Cia.cmake")
add_cia(Winks3DS RSF "${RT64_3DS_DIR}/cia/template.rsf" TITLE "${G_TITLE}" PRODUCT "40WINKS-3DS" UNIQUEID 0xF8C70
        ICON "${CMAKE_CURRENT_LIST_DIR}/icon.png" DESCRIPTION "${G_DESCRIPTION}" AUTHOR "${G_VERSION}"
        BANNER_PNG "${CMAKE_CURRENT_LIST_DIR}/banner.png" BANNER_WAV "${CMAKE_CURRENT_LIST_DIR}/banner.wav"
        OLD3DS_MODE 80MB)
