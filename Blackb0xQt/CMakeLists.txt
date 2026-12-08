cmake_minimum_required(VERSION 3.20)
if(APPLE)
    project(Blackb0xQt VERSION 1.0.0 LANGUAGES C CXX OBJCXX)
else()
    project(Blackb0xQt VERSION 1.0.0 LANGUAGES C CXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt meta-object / resource generation
set(CMAKE_AUTOMOC ON)

# Policy settings
cmake_policy(SET CMP0077 NEW)  # option() honors normal variables

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Qt6 configuration
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network Concurrent)

# vcpkg dependencies (Windows)
if(WIN32)
    find_package(OpenSSL REQUIRED)
    find_package(ZLIB REQUIRED)
    find_package(BZip2 REQUIRED)
    find_package(PNG REQUIRED)
    find_package(CURL CONFIG REQUIRED)
    find_package(unofficial-libplist CONFIG REQUIRED)
    find_package(unofficial-libusbmuxd CONFIG REQUIRED)
    find_package(unofficial-libimobiledevice CONFIG REQUIRED)
    find_package(unofficial-libirecovery CONFIG REQUIRED)
    find_package(libusb CONFIG QUIET)
    if(NOT TARGET libusb::libusb AND NOT LIBUSB_LIBRARY)
        find_path(LIBUSB_INCLUDE_DIR NAMES libusb.h PATH_SUFFIXES libusb-1.0)
        find_library(LIBUSB_LIBRARY NAMES libusb-1.0 libusb)
    endif()
    if(NOT TARGET libusb::libusb AND NOT LIBUSB_LIBRARY)
        message(FATAL_ERROR "libusb was not found")
    endif()

    add_compile_definitions(WIN32 _WINDOWS WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)

    # Clang 20 against the VS 18 (MSVC 14.5x) STL: the STL emits a hard
    # error unless this escape hatch is defined.  The ABI is compatible.
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_definitions(_ALLOW_COMPILER_AND_STL_VERSION_MISMATCH)
    endif()
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DWIN32_LEAN_AND_MEAN -DNOMINMAX")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DWIN32_LEAN_AND_MEAN -DNOMINMAX")

    # POSIX shims for the C libraries (MSVC / clang-cl)
    include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src/libs/compat/msvc)
    add_compile_options("/FI${CMAKE_CURRENT_SOURCE_DIR}/src/libs/compat/msvc/msvc_compat.h")
    
    # Windows subsystem (GUI app)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")
    
    # Link libraries
    set(PLATFORM_LIBS ws2_32 iphlpapi setupapi cfgmgr32 advapi32 user32 gdi32 shell32 ole32 uuid)
elseif(APPLE)
    find_library(COCOA Cocoa)
    find_library(IOKIT IOKit)
    find_library(COREFOUNDATION CoreFoundation)
    find_library(COREIMAGE CoreImage)
    set(PLATFORM_LIBS ${COCOA} ${IOKIT} ${COREFOUNDATION} ${COREIMAGE} -framework Foundation -framework AppKit)
else()
    # Linux
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(USB REQUIRED libusb-1.0)
    # Try to find GTK3, but make it optional
    pkg_check_modules(GTK3 QUIET gtk+-3.0)
    if(GTK3_FOUND)
        set(PLATFORM_LIBS ${GTK3_LIBRARIES} ${USB_LIBRARIES} dl pthread)
    else()
        message(WARNING "GTK3 not found, using Qt6 for GUI on Linux")
        # Use Qt6 on Linux as well
        set(PLATFORM_LIBS ${USB_LIBRARIES} dl pthread)
    endif()
    
    # Find dependencies
    find_package(OpenSSL REQUIRED)
    find_package(ZLIB REQUIRED)
    find_package(BZip2 REQUIRED)
    find_package(PNG REQUIRED)
    find_package(CURL REQUIRED)
    
    # Find libimobiledevice dependencies
    pkg_check_modules(LIBIRECOVERY REQUIRED libirecovery-1.0)
    pkg_check_modules(LIBIMOBILEDEVICE REQUIRED libimobiledevice-1.0)
    pkg_check_modules(LIBPLIST REQUIRED libplist-2.0)
    pkg_check_modules(LIBUSBMUXD REQUIRED libusbmuxd-2.0)
    pkg_check_modules(LIBIMOBILEDEVICE_GLUE REQUIRED libimobiledevice-glue-1.0)
    
    # Add include directories from pkg-config
    message(STATUS "LIBIMOBILEDEVICE_INCLUDE_DIRS: ${LIBIMOBILEDEVICE_INCLUDE_DIRS}")
    include_directories(${LIBIRECOVERY_INCLUDE_DIRS})
    include_directories(${LIBIMOBILEDEVICE_INCLUDE_DIRS})
    include_directories(${LIBPLIST_INCLUDE_DIRS})
    include_directories(${LIBUSBMUXD_INCLUDE_DIRS})
    include_directories(${LIBIMOBILEDEVICE_GLUE_INCLUDE_DIRS})
endif()

# Add mobile device include directories globally for all targets
include_directories(${LIBIRECOVERY_INCLUDE_DIRS})
include_directories(/usr/include)
include_directories(${LIBPLIST_INCLUDE_DIRS})
include_directories(${LIBUSBMUXD_INCLUDE_DIRS})
include_directories(${LIBIMOBILEDEVICE_GLUE_INCLUDE_DIRS})

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/libs
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/include
)

# Add subdirectories
add_subdirectory(third_party)
add_subdirectory(src/libs)
add_subdirectory(src/gui)

# Installation
install(TARGETS Blackb0xQt
    RUNTIME DESTINATION bin
    BUNDLE DESTINATION .
)

# CPack configuration for packaging
set(CPACK_PACKAGE_NAME "Blackb0x")
set(CPACK_PACKAGE_VENDOR "NSSpiral")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Apple TV 2/3 Jailbreak Tool")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_GENERATOR "ZIP")
if(WIN32)
    set(CPACK_GENERATOR "ZIP;NSIS")
endif()
include(CPack)
