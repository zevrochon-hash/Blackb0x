# Core C libraries from the original Blackb0x project
# These are the libraries that need to be ported/compiled for Windows

cmake_minimum_required(VERSION 3.20)

# Platform-specific compatibility
if(WIN32)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS _GNU_SOURCE)
    # Add Windows compatibility functions
    add_library(compat STATIC compat/windows_compat.c)
    target_include_directories(compat PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/compat)
endif()

# libbootkit - for Apple TV 3,2 booting
add_library(libbootkit STATIC
    libbootkit/libbootkit.c
    libbootkit/config.h
    libbootkit/payload.h
    libbootkit/libbootkit.h
)
target_include_directories(libbootkit PUBLIC libbootkit)
target_compile_definitions(libbootkit PRIVATE -DHAVE_CONFIG_H)
if(WIN32)
    target_link_libraries(libbootkit PRIVATE compat)
endif()

# libcbpatcher - CBPatcher for kernel patching
add_library(libcbpatcher STATIC
    libcbpatcher/CBPatcher.c
    libcbpatcher/CBPatch.h
    libcbpatcher/CBPUtils.h
    libcbpatcher/mac_policy.h
    libcbpatcher/CBPatcher.h
)
target_include_directories(libcbpatcher PUBLIC libcbpatcher)

# libiboot32patcher - iBoot32 patcher
add_library(libiboot32patcher STATIC
    libiboot32patcher/libiboot32patcher.c
    libiboot32patcher/iBoot32Patcher.h
    libiboot32patcher/arm32_defs.h
    libiboot32patcher/finders.h
    libiboot32patcher/functions.h
    libiboot32patcher/patchers.h
    libiboot32patcher/libiboot32patcher.h
)
target_include_directories(libiboot32patcher PUBLIC libiboot32patcher)

# libxpwntool - xpwntool for decryption
add_library(libxpwntool STATIC
    libxpwntool/xpwntool.c
    libxpwntool/xpwntool.h
    libxpwntool/abstractfile.h
    libxpwntool/common.h
    libxpwntool/dmg.h
    libxpwntool/dmgfile.h
    libxpwntool/dmglib.h
    libxpwntool/8900.h
)
target_include_directories(libxpwntool PUBLIC libxpwntool)
target_link_libraries(libxpwntool PUBLIC ${OPENSSL_LIBRARIES} ${LIBZ_LIBRARIES} ${LIBBZ2_LIBRARIES} ${LIBLZMA_LIBRARIES})

# Custom patcher library (from Patcher.mm logic)
add_library(blackb0x_patcher STATIC
    patcher.cpp
    patcher.h
    ipsw.cpp
    ipsw.h
    ipsw_downloader.cpp
    ipsw_downloader.h
)
target_include_directories(blackb0x_patcher PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(blackb0x_patcher PUBLIC
    libiboot32patcher
    libcbpatcher
    libxpwntool
    ${OPENSSL_LIBRARIES}
    ${LIBZ_LIBRARIES}
)

# Device manager library (from DeviceManager.m logic)
add_library(blackb0x_device STATIC
    device_manager.cpp
    device_manager.h
    checkm8.cpp
    checkm8.h
    shatter.cpp
    shatter.h
)
target_include_directories(blackb0x_device PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(blackb0x_device PUBLIC
    libirecovery
    libimobiledevice
    libplist
    libusbmuxd
    libbootkit
    ${OPENSSL_LIBRARIES}
)

# Create a combined core library
add_library(blackb0x_core STATIC
    blackb0x.cpp
    blackb0x.h
)
target_link_libraries(blackb0x_core PUBLIC
    blackb0x_patcher
    blackb0x_device
    Qt6::Core
    Qt6::Network
    Qt6::Concurrent
)
