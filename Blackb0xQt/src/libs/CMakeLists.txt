# Core C libraries from the original Blackb0x project, plus vendored
# third-party sources required to build them on Windows/Linux.

cmake_minimum_required(VERSION 3.20)

# ---------------------------------------------------------------------------
# Platform dependency plumbing
# ---------------------------------------------------------------------------
if(WIN32)
    set(MOBILE_LIBS
        unofficial::libimobiledevice::libimobiledevice
        unofficial::libusbmuxd::libusbmuxd
        unofficial::libplist::libplist
        unofficial::libirecovery::libirecovery
    )
    if(TARGET libusb::libusb)
        list(APPEND MOBILE_LIBS libusb::libusb)
    elseif(LIBUSB_LIBRARY)
        list(APPEND MOBILE_LIBS ${LIBUSB_LIBRARY})
    endif()
    set(MOBILE_INCLUDE_DIRS ${LIBUSB_INCLUDE_DIR})
    set(CORE_EXTRA_LIBS ws2_32 iphlpapi setupapi cfgmgr32 advapi32 user32 gdi32 shell32 ole32 uuid)
else()
    set(MOBILE_LIBS
        ${LIBIRECOVERY_LIBRARIES}
        ${LIBIMOBILEDEVICE_LIBRARIES}
        ${LIBPLIST_LIBRARIES}
        ${LIBUSBMUXD_LIBRARIES}
        ${LIBIMOBILEDEVICE_GLUE_LIBRARIES}
        ${USB_LIBRARIES}
    )
    set(MOBILE_INCLUDE_DIRS
        ${LIBIRECOVERY_INCLUDE_DIRS}
        ${LIBIMOBILEDEVICE_INCLUDE_DIRS}
        ${LIBPLIST_INCLUDE_DIRS}
        ${LIBUSBMUXD_INCLUDE_DIRS}
        ${LIBIMOBILEDEVICE_GLUE_INCLUDE_DIRS}
        ${USB_INCLUDE_DIRS}
    )
    set(CORE_EXTRA_LIBS ${CMAKE_DL_LIBS} pthread)
endif()

# Interface target carrying mobile-device headers and libraries.
add_library(mobiledevice_includes INTERFACE)
target_include_directories(mobiledevice_includes INTERFACE ${MOBILE_INCLUDE_DIRS})
target_link_libraries(mobiledevice_includes INTERFACE ${MOBILE_LIBS})

# ---------------------------------------------------------------------------
# Platform compatibility
# ---------------------------------------------------------------------------
if(WIN32)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS _GNU_SOURCE)
    add_library(compat STATIC compat/windows_compat.c)
    target_include_directories(compat PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/compat)
endif()

# ---------------------------------------------------------------------------
# libbootkit - for Apple TV 3,2 booting
# ---------------------------------------------------------------------------
add_library(libbootkit STATIC
    libbootkit/libbootkit.c
    libbootkit/config.h
    libbootkit/payload.h
    libbootkit/libbootkit.h
)
target_include_directories(libbootkit PUBLIC libbootkit)
target_compile_definitions(libbootkit PRIVATE -DHAVE_CONFIG_H)
target_link_libraries(libbootkit PUBLIC mobiledevice_includes)
if(WIN32)
    target_link_libraries(libbootkit PRIVATE compat)
endif()

# ---------------------------------------------------------------------------
# libcbpatcher - CBPatcher for kernel patching
# ---------------------------------------------------------------------------
add_library(libcbpatcher STATIC
    libcbpatcher/CBPatcher.c
    libcbpatcher/CBPatch.c
    libcbpatcher/CBPUtils.c
    libcbpatcher/CBPatch.h
    libcbpatcher/CBPUtils.h
    libcbpatcher/mac_policy.h
    CBPatcher.h
    CBPatch.h
)
target_include_directories(libcbpatcher PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} libcbpatcher)
if(WIN32)
    target_link_libraries(libcbpatcher PRIVATE compat)
endif()

# ---------------------------------------------------------------------------
# libiboot32patcher - iBoot32 patcher
# ---------------------------------------------------------------------------
add_library(libiboot32patcher STATIC
    libiboot32patcher/libiboot32patcher.c
    libiboot32patcher/finders.c
    libiboot32patcher/functions.c
    libiboot32patcher/patchers.c
    libiboot32patcher/iBoot32Patcher.h
    libiboot32patcher/arm32_defs.h
    libiboot32patcher/finders.h
    libiboot32patcher/functions.h
    libiboot32patcher/patchers.h
    libiboot32patcher.h
)
target_include_directories(libiboot32patcher PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} libiboot32patcher)

# ---------------------------------------------------------------------------
# libxpwntool - xpwntool wrapper around vendored xpwn
# ---------------------------------------------------------------------------
add_library(libxpwntool STATIC
    libxpwntool/xpwntool.c
    xpwntool.h
)
target_include_directories(libxpwntool PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(libxpwntool PUBLIC xpwn_full)

# ---------------------------------------------------------------------------
# blackb0x_patcher - IPSW / image patching logic
# ---------------------------------------------------------------------------
add_library(blackb0x_patcher STATIC
    patcher.cpp
    patcher.h
    dmg_patch.cpp
    dmg_patch.h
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
    fragmentzip
    mobiledevice_includes
    OpenSSL::SSL OpenSSL::Crypto
    ZLIB::ZLIB
    BZip2::BZip2
    Qt6::Core
    Qt6::Network
)
if(TARGET LibLZMA::LibLZMA)
    target_link_libraries(blackb0x_patcher PUBLIC LibLZMA::LibLZMA)
endif()

# ---------------------------------------------------------------------------
# blackb0x_device - device detection / exploit / component sending
# ---------------------------------------------------------------------------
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
    libbootkit
    OpenSSL::SSL OpenSSL::Crypto
    ZLIB::ZLIB
    BZip2::BZip2
    Qt6::Core
    ${CORE_EXTRA_LIBS}
)

# ---------------------------------------------------------------------------
# blackb0x_core - combined application core
# ---------------------------------------------------------------------------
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
