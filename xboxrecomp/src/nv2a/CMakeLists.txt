# NV2A GPU Emulation Library
# Extracted from xemu (https://github.com/xemu-project/xemu)
#
# Register handlers: PMC, PBUS, PTIMER, PFB, PCRTC, PRAMDAC, PFIFO, PGRAPH
# MMIO interception via VEH (Vectored Exception Handling)
# Push buffer parsing and command dispatch

add_library(xbox_nv2a STATIC
    nv2a_core.c
    nv2a_pgraph_d3d11.c
    nv2a_hdtex.c
    nv2a_btnicons.c
    nv2a_vsh_cpu.c
    nv2a_psh.c
    nv2a_pb_replay.c
    nv2a_live_pb.c
    nv2a_mmio_hook.c
    nv2a_pb_test.c
)

target_include_directories(xbox_nv2a PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(MSVC)
    target_compile_options(xbox_nv2a PRIVATE
        /W3
        /wd4244
        /wd4146
        /wd4267
    )
    target_compile_definitions(xbox_nv2a PRIVATE
        _CRT_SECURE_NO_WARNINGS
    )
else()
    target_compile_options(xbox_nv2a PRIVATE -Wall -Wextra -Wno-unused-parameter -O2)
endif()

target_link_libraries(xbox_nv2a PRIVATE platform)
# nv2a_live_pb.c creates the host D3D8 device the translator draws into
target_link_libraries(xbox_nv2a PUBLIC xbox_d3d8)
if(WIN32)
    target_link_libraries(xbox_nv2a PRIVATE kernel32)
endif()
# Switch: libpng (devkitPro portlibs, switch-libpng) decodes the Nintendo
# style's Configure Controller picture (nv2a_btnicons.c). Without it the
# Switch build keeps the original picture there.
if(NINTENDO_SWITCH)
    find_path(BTNICONS_PNG_INCLUDE png.h)
    find_library(BTNICONS_PNG_LIBRARY png)
    find_library(BTNICONS_Z_LIBRARY z)
    if(BTNICONS_PNG_INCLUDE AND BTNICONS_PNG_LIBRARY AND BTNICONS_Z_LIBRARY)
        target_include_directories(xbox_nv2a PRIVATE ${BTNICONS_PNG_INCLUDE})
        target_compile_definitions(xbox_nv2a PRIVATE BTNICONS_LIBPNG=1)
        target_link_libraries(xbox_nv2a PRIVATE ${BTNICONS_PNG_LIBRARY} ${BTNICONS_Z_LIBRARY} m)
    else()
        message(STATUS "libpng not found: the Switch Pro Controller picture is left out")
    endif()
endif()
