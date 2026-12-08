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
    CBPatcher.h
    CBPatch.h
)
target_include_directories(libcbpatcher PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} libcbpatcher)

# libiboot32patcher - iBoot32 patcher
add_library(libiboot32patcher STATIC
    libiboot32patcher/libiboot32patcher.c
    libiboot32patcher/iBoot32Patcher.h
    libiboot32patcher/arm32_defs.h
    libiboot32patcher/finders.h
    libiboot32patcher/functions.h
    libiboot32patcher/patchers.h
    libiboot32patcher.h
)
target_include_directories(libiboot32patcher PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} libiboot32patcher)

# libxpwntool - xpwntool for decryption
add_library(libxpwntool STATIC
    libxpwntool/xpwntool.c
    xpwntool.h
    libxpwntool/abstractfile.h
    libxpwntool/common.h
    libxpwntool/dmg.h
    libxpwntool/dmgfile.h
    libxpwntool/dmglib.h
    libxpwntool/8900.h
)
target_include_directories(libxpwntool PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} libxpwntool)
target_link_libraries(libxpwntool PUBLIC OpenSSL::SSL OpenSSL::Crypto ZLIB::ZLIB BZip2::BZip2)
if(LZMA_FOUND)
    target_link_libraries(libxpwntool PUBLIC LZMA::LZMA)
endif()

# Custom patcher library (from Patcher.mm logic)
add_library(blackb0x_patcher STATIC
    patcher.cpp
    patcher.h
    ipsw.cpp
    ipsw.h
    ipsw_downloader.cpp
    ipsw_downloader.h
)
target_include_directories(blackb0x_patcher PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} libcbpatcher)
target_link_libraries(blackb0x_patcher PUBLIC
    libiboot32patcher
    libcbpatcher
    libxpwntool
    OpenSSL::SSL OpenSSL::Crypto
    ZLIB::ZLIB
    Qt6::Core
    Qt6::Network
    mobiledevice_includes
)

# Create an interface library for mobile device include directories
add_library(mobiledevice_includes INTERFACE)
target_include_directories(mobiledevice_includes INTERFACE
    ${LIBIMOBILEDEVICE_INCLUDE_DIRS}
    ${LIBIRECOVERY_INCLUDE_DIRS}
    ${LIBPLIST_INCLUDE_DIRS}
    ${LIBUSBMUXD_INCLUDE_DIRS}
    ${LIBIMOBILEDEVICE_GLUE_INCLUDE_DIRS}
    ${LIBUSB_INCLUDE_DIRS}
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
    mobiledevice_includes
    ${CMAKE_THREAD_LIBS_INIT}
    ${OPENSSL_SSL_LIBRARY} ${OPENSSL_CRYPTO_LIBRARY}
    ${ZLIB_LIBRARIES}
    ${BZIP2_LIBRARIES}
    ${LIBUSB_1_LIBRARIES}
    ${LIBPLIST_2_LIBRARIES}
    ${LIBUSBMUXD_LIBRARIES}
    ${LIBIMOBILEDEVICE_1_LIBRARIES}
    ${LIBIRECOVERY_1_LIBRARIES}
    libbootkit
    Qt6::Core
)

# Create a combined core library
add_library(blackb0x_core STATIC
    blackb0x.cpp
    blackb0x.h
)
target_link_libraries(blackb0x_core PUBLIC
    blackb0x_patcher
    blackb0x_device
    mobiledevice_includes
    Qt6::Core
    Qt6::Network
    Qt6::Concurrent
)
