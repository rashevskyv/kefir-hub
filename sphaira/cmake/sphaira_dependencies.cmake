include(FetchContent)
set(FETCHCONTENT_QUIET FALSE)

FetchContent_Declare(ftpsrv
    GIT_REPOSITORY https://github.com/ITotalJustice/ftpsrv.git
    GIT_TAG 85b3cf0
    SOURCE_SUBDIR NONE
    # allow anonymous (no login) FTP access with any/empty username - see script.
    PATCH_COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_ftpsrv.cmake
)

FetchContent_Declare(libhaze
    GIT_REPOSITORY https://github.com/ITotalJustice/libhaze.git
    GIT_TAG 0be1523
    PATCH_COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_libhaze.cmake
)

if (NINTENDO_SWITCH2)
    # Switch 2 (libounce toolchain): deko3d drives only the Switch 1 GPU. Take nanovg.c from
    # the fork, render through upstream nanovg_gl.h (GLES3 on OunceVK's EGL); target below.
    FetchContent_Declare(nanovg
        GIT_REPOSITORY https://github.com/ITotalJustice/nanovg-deko3d.git
        GIT_TAG 845c9fc
        SOURCE_SUBDIR NONE
    )
    FetchContent_Declare(nanovg_gl
        GIT_REPOSITORY https://github.com/memononen/nanovg.git
        GIT_TAG ce3bf745eb2d2dbc14a50bf2446783f691ac4353
        SOURCE_SUBDIR NONE
    )
    FetchContent_MakeAvailable(nanovg_gl)
else()
FetchContent_Declare(nanovg
    GIT_REPOSITORY https://github.com/ITotalJustice/nanovg-deko3d.git
    GIT_TAG 845c9fc
    PATCH_COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_nanovg.cmake
)
endif()

FetchContent_Declare(stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 5c20573
)

FetchContent_Declare(yyjson
    GIT_REPOSITORY https://github.com/ibireme/yyjson.git
    GIT_TAG 0.11.1
)

FetchContent_Declare(minIni
    GIT_REPOSITORY https://github.com/ITotalJustice/minIni-nx.git
    GIT_TAG 6e952b6
)

FetchContent_Declare(zstd
    GIT_REPOSITORY https://github.com/facebook/zstd.git
    GIT_TAG v1.5.7
    SOURCE_SUBDIR build/cmake
)

FetchContent_Declare(libusbhsfs
    GIT_REPOSITORY https://github.com/ITotalJustice/libusbhsfs.git
    GIT_TAG d0a973e
    PATCH_COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_libusbhsfs.cmake
)

FetchContent_Declare(libnxtc
    GIT_REPOSITORY https://github.com/ITotalJustice/libnxtc.git
    GIT_TAG 0d369b8
)

FetchContent_Declare(nvjpg
    GIT_REPOSITORY https://github.com/ITotalJustice/oss-nvjpg.git
    GIT_TAG 45680e7
    # NvMap::free() frees the decode buffer while it is still marked uncached - see script.
    PATCH_COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_nvjpg.cmake
)

FetchContent_Declare(libsmb2
    GIT_REPOSITORY https://github.com/sahlberg/libsmb2.git
    GIT_TAG v4.0.0
    # runs at every configure, and patch -N adds the compat.h part again each time: skip a patched tree.
    PATCH_COMMAND grep -q smb2_utf8_to_utf16 include/libsmb2-private.h || patch -p1 -N -i ${CMAKE_CURRENT_SOURCE_DIR}/../assets/patches/libsmb2.patch || true
)

FetchContent_Declare(libnfs
    GIT_REPOSITORY https://github.com/ITotalJustice/libnfs.git
    GIT_TAG 65f3e11
)

set(USE_NEW_ZSTD ON)
# has issues with some homebrew and game icons (oxenfree, overwatch2).
set(USE_NVJPG ON)
if (NINTENDO_SWITCH2)
    set(USE_NVJPG OFF) # Tegra X1 hardware jpeg decoder
endif()

set(ZSTD_BUILD_STATIC ON)
set(ZSTD_BUILD_SHARED OFF)
set(ZSTD_BUILD_COMPRESSION OFF)
set(ZSTD_BUILD_DECOMPRESSION ON)
set(ZSTD_BUILD_DICTBUILDER OFF)
set(ZSTD_LEGACY_SUPPORT OFF)
set(ZSTD_MULTITHREAD_SUPPORT OFF)
set(ZSTD_BUILD_PROGRAMS OFF)
set(ZSTD_BUILD_TESTS OFF)

set(MININI_LIB_NAME minIni)
set(MININI_USE_STDIO ON)
set(MININI_USE_NX OFF)
set(MININI_USE_FLOAT OFF)

if (CMAKE_BUILD_TYPE STREQUAL "Debug" OR CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
    set(NANOVG_DEBUG ON)
endif()
set(NANOVG_NO_JPEG OFF)
set(NANOVG_NO_PNG OFF)
set(NANOVG_NO_BMP ON)
set(NANOVG_NO_PSD ON)
set(NANOVG_NO_TGA ON)
set(NANOVG_NO_GIF ON)
set(NANOVG_NO_HDR ON)
set(NANOVG_NO_PIC ON)
set(NANOVG_NO_PNM ON)

set(YYJSON_DISABLE_READER OFF)
set(YYJSON_DISABLE_WRITER OFF)
set(YYJSON_DISABLE_UTILS ON)
set(YYJSON_DISABLE_FAST_FP_CONV ON)
set(YYJSON_DISABLE_NON_STANDARD ON)
set(YYJSON_DISABLE_UTF8_VALIDATION ON)
set(YYJSON_DISABLE_UNALIGNED_MEMORY_ACCESS OFF)

# NTFS only (needs the devkitPro package switch-ntfs-3g). USBHSFS_GPL would add ext4 too,
# at the cost of a bigger binary. FAT32/exFAT are always on.
set(USBHSFS_GPL OFF)
set(USBHSFS_NTFS ON)
set(USBHSFS_SXOS_DISABLE ON)

set(ENABLE_DOCUMENTATION OFF CACHE BOOL "Build documentation" FORCE)
set(ENABLE_EXAMPLES OFF CACHE BOOL "Build example programs" FORCE)
set(ENABLE_TESTS OFF CACHE BOOL "Build tests" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries" FORCE)
set(CMAKE_DISABLE_FIND_PACKAGE_OpenSSL ON)
set(CMAKE_DISABLE_FIND_PACKAGE_GSSAPI ON)
set(OPENSSL_INCLUDE_DIR ${CMAKE_CURRENT_BINARY_DIR})
add_compile_definitions(__SWITCH__)

# Each configure must give the same compiler flags as the last one, or all files build again:
# libnfs leaves CORE_LIBRARIES in the cache and libsmb2 of the next configure links it,
# libusbhsfs puts the time of the configure into a define.
unset(CORE_LIBRARIES CACHE)
set(ENV{SOURCE_DATE_EPOCH} 0)
FetchContent_MakeAvailable(
    ftpsrv
    libhaze
    nanovg
    stb
    minIni
    yyjson
    zstd
    libusbhsfs
    libnxtc
    nvjpg
    libsmb2
    libnfs
)
unset(ENV{SOURCE_DATE_EPOCH})

# a name and not the text of the version: see include/app_version.hpp.
target_compile_definitions(libhaze PRIVATE SPHAIRA_VERSION=APP_VERSION)
target_compile_options(libhaze PRIVATE -include ${CMAKE_CURRENT_SOURCE_DIR}/include/app_version.hpp)
target_compile_definitions(smb2 PRIVATE -D__SWITCH__)
target_sources(smb2 PRIVATE ${libsmb2_SOURCE_DIR}/lib/compat.c)

if (EXISTS "$ENV{DEVKITPRO}/libnx/include/switch/nacp.h")
    file(READ "$ENV{DEVKITPRO}/libnx/include/switch/nacp.h" LIBNX_NACP_HEADER)
    if (LIBNX_NACP_HEADER MATCHES "NacpLanguageEntryData[ \t\r\n]+lang_data")
        file(READ "${libnxtc_SOURCE_DIR}/source/nxtc.c" LIBNXTC_SOURCE)
        string(REPLACE "nacp->lang_data.lang_data.lang" "nacp->lang_data.lang" LIBNXTC_PATCHED "${LIBNXTC_SOURCE}")
        string(REPLACE "nacp->lang[" "nacp->lang_data.lang[" LIBNXTC_PATCHED "${LIBNXTC_PATCHED}")
        if (NOT LIBNXTC_PATCHED STREQUAL LIBNXTC_SOURCE)
            file(WRITE "${libnxtc_SOURCE_DIR}/source/nxtc.c" "${LIBNXTC_PATCHED}")
        endif()
    endif()
endif()

# Switch 2 icons are ~200 KiB: the 128 KiB cap kept every Switch 2 game out of the title
# cache, so a card game had no name once its card was out. Idempotent.
file(READ "${libnxtc_SOURCE_DIR}/source/nxtc.c" LIBNXTC_SOURCE)
string(REPLACE "#define NACP_MAX_ICON_SIZE      0x20000" "#define NACP_MAX_ICON_SIZE      0x80000" LIBNXTC_PATCHED "${LIBNXTC_SOURCE}")
if (NOT LIBNXTC_PATCHED STREQUAL LIBNXTC_SOURCE)
    file(WRITE "${libnxtc_SOURCE_DIR}/source/nxtc.c" "${LIBNXTC_PATCHED}")
endif()

# PATCH_COMMAND only runs when the dependency is (re)populated, so an existing
# _deps checkout never picks up a newly added patch. the script is idempotent,
# so just run it again at configure time.
execute_process(
    COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_ftpsrv.cmake
    WORKING_DIRECTORY ${ftpsrv_SOURCE_DIR}
    RESULT_VARIABLE ftpsrv_patch_result
)
if (NOT ftpsrv_patch_result EQUAL 0)
    message(FATAL_ERROR "failed to patch ftpsrv: ${ftpsrv_patch_result}")
endif()

execute_process(
    COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_libhaze.cmake
    WORKING_DIRECTORY ${libhaze_SOURCE_DIR}
    RESULT_VARIABLE libhaze_patch_result
)
if (NOT libhaze_patch_result EQUAL 0)
    message(FATAL_ERROR "failed to patch libhaze: ${libhaze_patch_result}")
endif()

if (NOT NINTENDO_SWITCH2)
execute_process(
    COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_nanovg.cmake
    WORKING_DIRECTORY ${nanovg_SOURCE_DIR}
    RESULT_VARIABLE nanovg_patch_result
)
if (NOT nanovg_patch_result EQUAL 0)
    message(FATAL_ERROR "failed to patch nanovg: ${nanovg_patch_result}")
endif()
endif()

execute_process(
    COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_libusbhsfs.cmake
    WORKING_DIRECTORY ${libusbhsfs_SOURCE_DIR}
    RESULT_VARIABLE libusbhsfs_patch_result
)
if (NOT libusbhsfs_patch_result EQUAL 0)
    message(FATAL_ERROR "failed to patch libusbhsfs: ${libusbhsfs_patch_result}")
endif()

if (USE_NVJPG)
    execute_process(
        COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_nvjpg.cmake
        WORKING_DIRECTORY ${nvjpg_SOURCE_DIR}
        RESULT_VARIABLE nvjpg_patch_result
    )
    if (NOT nvjpg_patch_result EQUAL 0)
        message(FATAL_ERROR "failed to patch nvjpg: ${nvjpg_patch_result}")
    endif()
endif()

set(FTPSRV_LIB_BUILD TRUE)
set(FTPSRV_LIB_VFS_CUSTOM ${ftpsrv_SOURCE_DIR}/src/platform/nx/vfs_nx.h)
set(FTPSRV_LIB_PATH_SIZE 0x301)
set(FTPSRV_LIB_SESSIONS 16)
# the transfer loop moves at most one buffer per poll, so a bigger buffer means
# fewer round trips (and fewer LED/progress callbacks) per megabyte. upstream's
# sysmod build uses the same 512 KiB.
set(FTPSRV_LIB_BUF_SIZE 1024*512)

set(FTPSRV_LIB_CUSTOM_DEFINES
    USE_VFS_SAVE=$<BOOL:FALSE>
    USE_VFS_STORAGE=$<BOOL:TRUE>
    # disabled as it may conflict with the gamecard menu.
    USE_VFS_GC=$<BOOL:FALSE>
    USE_VFS_USBHSFS=$<BOOL:TRUE>
    VFS_NX_BUFFER_IO=$<BOOL:TRUE>
    # let sphaira handle init / closing of the hdd.
    USE_VFS_USBHSFS_INIT=$<BOOL:FALSE>
    # disable romfs mounting as otherwise we cannot write / modify sphaira.nro
    USE_VFS_ROMFS=$<BOOL:FALSE>
    FTP_SOCKET_HEADER="${ftpsrv_SOURCE_DIR}/src/platform/nx/socket_nx.h"
)

add_subdirectory(${ftpsrv_SOURCE_DIR} binary_dir)
# Keep BSD error reporting local to the FTP library's calls.
target_compile_definitions(ftpsrv PRIVATE
    bsdSocket=HubFtpBsdSocket
    bsdAccept=HubFtpBsdAccept
    bsdGetSockName=HubFtpBsdGetSockName
    bsdSend=HubFtpBsdSend
)
# ftpsrv puts the git commit of the Hub into a PUBLIC define that no library file uses:
# every commit would rebuild each file that links ftpsrv.
foreach(prop COMPILE_DEFINITIONS INTERFACE_COMPILE_DEFINITIONS)
    get_target_property(ftpsrv_defs ftpsrv ${prop})
    list(FILTER ftpsrv_defs EXCLUDE REGEX "^FTPSRV_VERSION_HASH=")
    set_target_properties(ftpsrv PROPERTIES ${prop} "${ftpsrv_defs}")
endforeach()

add_library(ftpsrv_helper
    ${ftpsrv_SOURCE_DIR}/src/platform/nx/vfs_nx.c
    ${ftpsrv_SOURCE_DIR}/src/platform/nx/vfs/vfs_nx_none.c
    ${ftpsrv_SOURCE_DIR}/src/platform/nx/vfs/vfs_nx_root.c
    ${ftpsrv_SOURCE_DIR}/src/platform/nx/vfs/vfs_nx_fs.c
    ${ftpsrv_SOURCE_DIR}/src/platform/nx/vfs/vfs_nx_storage.c
    ${ftpsrv_SOURCE_DIR}/src/platform/nx/vfs/vfs_nx_stdio.c
    ${ftpsrv_SOURCE_DIR}/src/platform/nx/vfs/vfs_nx_hdd.c
    ${ftpsrv_SOURCE_DIR}/src/platform/nx/utils.c
)

target_link_libraries(ftpsrv_helper PUBLIC ftpsrv libusbhsfs)
target_include_directories(ftpsrv_helper PUBLIC ${ftpsrv_SOURCE_DIR}/src/platform)

add_library(stb INTERFACE)
target_include_directories(stb INTERFACE ${stb_SOURCE_DIR})

if (NINTENDO_SWITCH2)
    add_library(nanovg
        ${nanovg_SOURCE_DIR}/source/nanovg.c
        ${CMAKE_CURRENT_SOURCE_DIR}/source/nanovg_gles.c
    )
    target_include_directories(nanovg PUBLIC ${nanovg_SOURCE_DIR}/include)
    target_include_directories(nanovg PRIVATE ${nanovg_SOURCE_DIR}/include/nanovg)
    # upstream nanovg/src also has an old stb_image.h: give its directory only to the GLES files.
    set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/source/nanovg_gles.c ${CMAKE_CURRENT_SOURCE_DIR}/source/app_gles.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/source/ui/offscreen.cpp
        PROPERTIES INCLUDE_DIRECTORIES ${nanovg_gl_SOURCE_DIR}/src)
    target_compile_definitions(nanovg PRIVATE STBI_NO_BMP STBI_NO_PSD STBI_NO_TGA STBI_NO_GIF STBI_NO_HDR STBI_NO_PIC STBI_NO_PNM)
    target_link_libraries(nanovg PRIVATE stb)
    set_target_properties(nanovg PROPERTIES C_STANDARD 99 C_EXTENSIONS ON)
endif()

add_library(libnxtc
    ${libnxtc_SOURCE_DIR}/source/nxtc.c
    ${libnxtc_SOURCE_DIR}/source/nxtc_log.c
    ${libnxtc_SOURCE_DIR}/source/nxtc_utils.c
)
target_include_directories(libnxtc PUBLIC ${libnxtc_SOURCE_DIR}/include)

if (USE_NVJPG)
    add_library(nvjpg
        ${nvjpg_SOURCE_DIR}/lib/decoder.cpp
        ${nvjpg_SOURCE_DIR}/lib/image.cpp
        ${nvjpg_SOURCE_DIR}/lib/surface.cpp
    )
    target_include_directories(nvjpg PUBLIC ${nvjpg_SOURCE_DIR}/include)
    set_target_properties(nvjpg PROPERTIES CXX_STANDARD 26)
endif()
