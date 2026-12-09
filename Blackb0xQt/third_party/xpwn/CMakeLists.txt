# Build a static libXPwn from the vendored xpwn sources.
# Only the pieces required by Blackb0x's xpwntool wrapper are compiled.

add_library(xpwn_full STATIC
    common/abstractfile.c
    common/base64.c

    minizip/unzip.c
    minizip/zip.c

    ipsw-patch/8900.c
    ipsw-patch/bspatch.c
    ipsw-patch/ibootim.c
    ipsw-patch/img2.c
    ipsw-patch/img3.c
    ipsw-patch/libxpwn.c
    ipsw-patch/lzss.c
    ipsw-patch/lzssfile.c
    ipsw-patch/nor_files.c
    ipsw-patch/plist.c

    # UDIF (DMG) reader/writer and HFS+ read/write support.  These are used
    # by the native ramdisk builder (replacing macOS hdiutil/tar).
    dmg/checksum.c
    dmg/dmgfile.c
    dmg/dmglib.c
    dmg/filevault.c
    dmg/io.c
    dmg/partition.c
    dmg/resources.c
    dmg/udif.c

    hfs/btree.c
    hfs/catalog.c
    hfs/extents.c
    hfs/fastunicodecompare.c
    hfs/flatfile.c
    hfs/hfscompress.c
    hfs/hfslib.c
    hfs/rawfile.c
    hfs/utility.c
    hfs/volume.c
    hfs/xattr.c
)

if(WIN32)
    target_sources(xpwn_full PRIVATE
        minizip/ioapi.c
        minizip/iowin32.c
    )
else()
    target_sources(xpwn_full PRIVATE minizip/ioapi.c)
endif()

target_include_directories(xpwn_full PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/includes
    ${CMAKE_CURRENT_SOURCE_DIR}/minizip
)

target_compile_definitions(xpwn_full PRIVATE HAVE_CRYPT)

target_link_libraries(xpwn_full PUBLIC
    OpenSSL::Crypto
    ZLIB::ZLIB
    BZip2::BZip2
    PNG::PNG
)

if(WIN32)
    target_link_libraries(xpwn_full PUBLIC gdi32)
endif()
