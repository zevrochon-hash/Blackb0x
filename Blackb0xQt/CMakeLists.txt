cmake_minimum_required(VERSION 3.20)
project(Blackb0xQt VERSION 1.0.0 LANGUAGES C CXX OBJCXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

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
    find_package(libusb REQUIRED)
    find_package(OpenSSL REQUIRED)
    find_package(libplist REQUIRED)
    find_package(libusbmuxd REQUIRED)
    find_package(libimobiledevice REQUIRED)
    find_package(libirecovery REQUIRED)
    find_package(libzip REQUIRED)
    find_package(zlib REQUIRED)
    find_package(bzip2 REQUIRED)
    find_package(lzma REQUIRED)
    find_package(curl REQUIRED)

    add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DWIN32_LEAN_AND_MEAN -DNOMINMAX")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DWIN32_LEAN_AND_MEAN -DNOMINMAX")
    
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
    pkg_check_modules(GTK3 REQUIRED gtk+-3.0)
    pkg_check_modules(USB REQUIRED libusb-1.0)
    set(PLATFORM_LIBS ${GTK3_LIBRARIES} ${USB_LIBRARIES} dl pthread)
endif()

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
