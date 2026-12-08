#!/bin/bash
#
# Create Linux release package for Blackb0x
#

set -e

VERSION="${1:-1.0.0}"
OUTPUT_DIR="${2:-release}"
CLEAN="${3:-false}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
INSTALL_DIR="${SCRIPT_DIR}/install"
RELEASE_DIR="${SCRIPT_DIR}/${OUTPUT_DIR}/Blackb0x-${VERSION}-linux-x86_64"
APPIMAGE_PATH="${SCRIPT_DIR}/${OUTPUT_DIR}/Blackb0x-${VERSION}-linux-x86_64.AppImage"

echo "========================================"
echo "Blackb0x Linux Release Creator"
echo "========================================"
echo "Version: ${VERSION}"
echo "Output: ${RELEASE_DIR}"

# Clean if requested
if [[ "${CLEAN}" == "true" ]]; then
    echo "Cleaning build directory..."
    rm -rf "${BUILD_DIR}" "${INSTALL_DIR}"
fi

# Create build directory
mkdir -p "${BUILD_DIR}"

# Configure
echo "Configuring CMake..."
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -B "${BUILD_DIR}" "${SCRIPT_DIR}"

# Build
echo "Building..."
cmake --build "${BUILD_DIR}" --parallel

# Install
echo "Installing..."
DESTDIR="${INSTALL_DIR}" cmake --install "${BUILD_DIR}"

# Create AppImage using linuxdeploy
echo "Creating AppImage..."

# Download linuxdeploy if not present
LINUXDEPLOY="${SCRIPT_DIR}/linuxdeploy-x86_64.AppImage"
LINUXDEPLOY_QT="${SCRIPT_DIR}/linuxdeploy-plugin-qt-x86_64.AppImage"

if [[ ! -f "${LINUXDEPLOY}" ]]; then
    wget -q "https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage" -O "${LINUXDEPLOY}"
    chmod +x "${LINUXDEPLOY}"
fi

if [[ ! -f "${LINUXDEPLOY_QT}" ]]; then
    wget -q "https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage" -O "${LINUXDEPLOY_QT}"
    chmod +x "${LINUXDEPLOY_QT}"
fi

# Create AppDir
APPDIR="${SCRIPT_DIR}/AppDir"
rm -rf "${APPDIR}"
mkdir -p "${APPDIR}/usr/bin"
mkdir -p "${APPDIR}/usr/share/applications"
mkdir -p "${APPDIR}/usr/share/icons/hicolor/256x256/apps"
mkdir -p "${APPDIR}/usr/share/metainfo"

# Copy executable
cp "${BUILD_DIR}/src/gui/Blackb0xQt" "${APPDIR}/usr/bin/"

# Create desktop file
cat > "${APPDIR}/usr/share/applications/blackb0x.desktop" << 'EOF'
[Desktop Entry]
Name=Blackb0x
Comment=Apple TV 2/3 Jailbreak Tool
Exec=Blackb0xQt
Icon=blackb0x
Type=Application
Categories=Utility;
Terminal=false
Keywords=jailbreak;apple;tv;atv;
EOF

# Copy icon
if [[ -f "${SCRIPT_DIR}/resources/icons/atv-icon.png" ]]; then
    cp "${SCRIPT_DIR}/resources/icons/atv-icon.png" "${APPDIR}/usr/share/icons/hicolor/256x256/apps/blackb0x.png"
else
    # Create placeholder icon
    convert -size 256x256 xc:transparent "${APPDIR}/usr/share/icons/hicolor/256x256/apps/blackb0x.png" 2>/dev/null || \
    python3 -c "
from PIL import Image, ImageDraw, ImageFont
img = Image.new('RGBA', (256, 256), (0, 0, 0, 0))
draw = ImageDraw.Draw(img)
draw.rounded_rectangle([28, 28, 228, 228], radius=40, fill=(33, 150, 243, 255), outline=(25, 118, 210, 255), width=6)
try:
    font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 72)
except:
    font = ImageFont.load_default()
draw.text((128, 128), 'ATV', fill=(255, 255, 255, 255), font=font, anchor='mm')
img.save('${APPDIR}/usr/share/icons/hicolor/256x256/apps/blackb0x.png')
"
fi

# Create AppStream metainfo
cat > "${APPDIR}/usr/share/metainfo/blackb0x.metainfo.xml" << EOF
<?xml version="1.0" encoding="UTF-8"?>
<component type="desktop-application">
  <id>com.nsspiral.Blackb0x</id>
  <name>Blackb0x</name>
  <summary>Apple TV 2/3 Jailbreak Tool</summary>
  <description>
    <p>Blackb0x is an untethered jailbreak tool for Apple TV 2nd and 3rd generation.</p>
    <p>Supported devices:</p>
    <ul>
      <li>Apple TV 2 (A1378) - tvOS 6.1.4 untethered, 7.1.2 tethered</li>
      <li>Apple TV 3 (A1427) - tvOS 7.2.1-7.9 untethered (requires checkm8-A5 via Arduino)</li>
      <li>Apple TV 3 (A1469) - tvOS 7.2.1-7.9 untethered, 6.0-6.2 tethered</li>
    </ul>
  </description>
  <project_license>GPL-3.0</project_license>
  <developer_name>NSSpiral</developer_name>
  <url type="homepage">https://github.com/zevrochon-hash/Blackb0x</url>
  <url type="bugtracker">https://github.com/zevrochon-hash/Blackb0x/issues</url>
  <url type="help">https://discord.gg/jb</url>
  <categories>
    <category>Utility</category>
  </categories>
  <keywords>
    <keyword>jailbreak</keyword>
    <keyword>apple</keyword>
    <keyword>tv</keyword>
    <keyword>atv</keyword>
  </keywords>
  <provides>
    <binary>Blackb0xQt</binary>
  </provides>
  <releases>
    <release version="${VERSION}" date="$(date +%Y-%m-%d)"/>
  </releases>
</component>
EOF

# Deploy with linuxdeploy
"${LINUXDEPLOY}" --appdir "${APPDIR}" --plugin qt --output appimage

# Move AppImage
mv Blackb0xQt-*.AppImage "${APPIMAGE_PATH}"

# Make executable
chmod +x "${APPIMAGE_PATH}"

# Create release directory with resources
mkdir -p "${RELEASE_DIR}/resources/keys"
mkdir -p "${RELEASE_DIR}/resources/payloads"
mkdir -p "${RELEASE_DIR}/resources/icons"

cp -r "${SCRIPT_DIR}/resources/keys/"* "${RELEASE_DIR}/resources/keys/" 2>/dev/null || true
cp -r "${SCRIPT_DIR}/resources/payloads/"* "${RELEASE_DIR}/resources/payloads/" 2>/dev/null || true
cp -r "${SCRIPT_DIR}/resources/icons/"* "${RELEASE_DIR}/resources/icons/" 2>/dev/null || true

# Copy documentation
cp "${SCRIPT_DIR}/README.md" "${RELEASE_DIR}/"
cat > "${RELEASE_DIR}/LICENSE.txt" << 'EOF'
Blackb0x - Apple TV 2/3 Jailbreak Tool
Copyright (C) 2020-2024 NSSpiral

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Original Blackb0x by NSSpiral (spiral)
Qt6 Port by zevrochon-hash

Credits:
- nyan_satan - libbootkit
- dora2ios - iBSS loader for AppleTV3,1
- tihmstar - etasonATV untether
- zzanehip - CBPatcher, iBoot32Patcher, xpwntool updates
- axi0mX - checkm8 exploit
- synackuk - checkm8-A5
- p0sixninja - SHAtter exploit
EOF

# Create tar.gz
cd "${SCRIPT_DIR}/${OUTPUT_DIR}"
tar -czf "Blackb0x-${VERSION}-linux-x86_64.tar.gz" "Blackb0x-${VERSION}-linux-x86_64"

echo "========================================"
echo "Release created successfully!"
echo "========================================"
echo "AppImage: ${APPIMAGE_PATH}"
echo "Package: ${SCRIPT_DIR}/${OUTPUT_DIR}/Blackb0x-${VERSION}-linux-x86_64.tar.gz"
echo "Size: $(du -h "${APPIMAGE_PATH}" | cut -f1)"
