# Third-party dependencies build configuration
# This file configures building all required C libraries for Windows

cmake_minimum_required(VERSION 3.20)

# Options for building dependencies
option(BUILD_LIBUSB "Build libusb from source" ON)
option(BUILD_OPENSSL "Build OpenSSL from source" ON)
option(BUILD_LIBPLIST "Build libplist from source" ON)
option(BUILD_LIBUSBMUXD "Build libusbmuxd from source" ON)
option(BUILD_LIBIMOBILEDEVICE "Build libimobiledevice from source" ON)
option(BUILD_LIBIRECOVERY "Build libirecovery from source" ON)
option(BUILD_LIBFRAGMENTZIP "Build libfragmentzip from source" ON)
option(BUILD_LIBIBOOT32PATCHER "Build libiboot32patcher from source" ON)
option(BUILD_LIBCBPATCHER "Build libcbpatcher from source" ON)
option(BUILD_LIBXPWNTOOL "Build libxpwntool from source" ON)
option(BUILD_LIBBOOTKIT "Build libbootkit from source" ON)

# Dependency versions
set(LIBUSB_VERSION "1.0.26")
set(OPENSSL_VERSION "3.0.13")
set(LIBPLIST_VERSION "2.3.0")
set(LIBUSBMUXD_VERSION "2.0.2")
set(LIBIMOBILEDEVICE_VERSION "1.3.0")
set(LIBIRECOVERY_VERSION "1.0.0")
set(LIBFRAGMENTZIP_VERSION "1.0.0")

# ExternalProject_Add for each dependency
include(ExternalProject)

# Function to add a dependency
function(add_dependency name url version)
    set(prefix ${CMAKE_CURRENT_BINARY_DIR}/${name})
    set(install_dir ${CMAKE_CURRENT_BINARY_DIR}/install)
    
    ExternalProject_Add(${name}
        URL ${url}
        URL_HASH ""
        PREFIX ${prefix}
        CONFIGURE_COMMAND ""
        BUILD_COMMAND ""
        INSTALL_COMMAND ""
        LOG_DOWNLOAD ON
        LOG_CONFIGURE ON
        LOG_BUILD ON
        LOG_INSTALL ON
    )
    
    set(${name}_INSTALL_DIR ${install_dir} PARENT_SCOPE)
endfunction()

# Since these are complex C libraries with their own build systems,
# we'll use FetchContent or pre-built binaries for Windows
# For now, we'll set up the structure and use vcpkg or conan for actual builds

# Create a toolchain file for cross-compilation
if(WIN32 AND NOT CMAKE_CROSSCOMPILING)
    message(STATUS "Native Windows build - will use vcpkg for dependencies")
    # vcpkg integration
    if(DEFINED ENV{VCPKG_ROOT})
        set(CMAKE_TOOLCHAIN_FILE "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
            CACHE STRING "Vcpkg toolchain file")
    endif()
    
    # Find vcpkg packages
    find_package(libusb REQUIRED)
    find_package(OpenSSL REQUIRED)
    find_package(libplist REQUIRED)
    find_package(libusbmuxd REQUIRED)
    find_package(libimobiledevice REQUIRED)
    find_package(libirecovery REQUIRED)
    find_package(libfragmentzip REQUIRED)
else()
    message(STATUS "Cross-compilation or non-Windows build - dependencies handled separately")
endif()

# Include directories for built dependencies
include_directories(${CMAKE_CURRENT_BINARY_DIR}/install/include)

# Link directories
link_directories(${CMAKE_CURRENT_BINARY_DIR}/install/lib)
