# Build libfragmentzip (vendored from tihmstar/libfragmentzip).

add_library(fragmentzip STATIC
    libfragmentzip/libfragmentzip.c
)

target_include_directories(fragmentzip PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(fragmentzip PUBLIC
    CURL::libcurl
    ZLIB::ZLIB
)
