# Blackb0x Qt - Windows Port

A cross-platform Qt6 port of the Blackb0x Apple TV 2/3 jailbreak tool, originally written in Objective-C for macOS.

## Overview

This project ports the Blackb0x jailbreak tool to Windows using Qt6 (C++) while maintaining compatibility with the original C libraries:
- **libirecovery** - iBoot/iBSS/iBEC communication
- **libimobiledevice** - AFC, lockdown, diagnostics relay
- **libfragmentzip** - Partial IPSW downloading
- **libiboot32patcher** - iBoot32 patching
- **libcbpatcher** - Kernel patching
- **libxpwntool** - Image decryption/encryption
- **libbootkit** - Apple TV 3,2 booting

## Supported Devices

| Device | Model | Untethered | Tethered |
|--------|-------|------------|----------|
| Apple TV 2 | A1378 (AppleTV2,1) | tvOS 6.1.4 | tvOS 7.1.2 |
| Apple TV 3 | A1427 (AppleTV3,1) | tvOS 7.2.1-7.9 | tvOS 6.0-6.2 |
| Apple TV 3 | A1469 (AppleTV3,2) | tvOS 7.2.1-7.9 | tvOS 6.0-6.2 |

## Building on Windows

### Prerequisites

1. **Visual Studio 2022** (Community or higher) with C++ workload
2. **vcpkg** - C++ package manager
3. **CMake 3.20+**
4. **Qt6** (installed via vcpkg)
5. **Git**

### Install vcpkg

```powershell
# Clone vcpkg
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat

# Set VCPKG_ROOT environment variable
# Add to System Environment Variables: VCPKG_ROOT=C:\path\to\vcpkg
# Add to PATH: %VCPKG_ROOT%
```

### Install Dependencies

```powershell
# Install required packages
vcpkg install qt6-base qt6-declarative libusb openssl3 libplist libusbmuxd libimobiledevice libirecovery libfragmentzip libzip zlib bzip2 lzma curl --triplet x64-windows
```

### Build

```powershell
# Clone this repository
git clone https://github.com/zevrochon-hash/Blackb0x.git
cd Blackb0x/Blackb0xQt

# Build with the provided script
.\build-windows.ps1 -BuildType Release -Clean -Install -Package
```

Or manually with CMake:

```powershell
mkdir build
cd build
cmake -G "Visual Studio 17 2022" -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake ..
cmake --build . --config Release --parallel
cmake --install . --config Release --prefix ../install
```

### Building on Linux/macOS

```bash
# Install dependencies (Ubuntu/Debian)
sudo apt-get install cmake ninja-build libqt6widgets6 libqt6network6 libqt6concurrent6 \
    libusb-1.0-0-dev libssl-dev libplist-dev libusbmuxd-dev libimobiledevice-dev \
    libirecovery-dev libfragmentzip-dev libzip-dev

# Build
cd Blackb0xQt
./build-unix.sh Release Ninja --clean --install
```

## Project Structure

```
Blackb0xQt/
├── CMakeLists.txt              # Main CMake configuration
├── vcpkg.json                  # vcpkg dependencies
├── resources.qrc               # Qt resources (icons, keys, payloads)
├── build-windows.ps1           # Windows build script
├── build-unix.sh               # Linux/macOS build script
├── third_party/                # Third-party dependency configs
├── src/
│   ├── libs/                   # Core library ports
│   │   ├── CMakeLists.txt
│   │   ├── blackb0x.h/cpp      # Main application controller
│   │   ├── device_manager.h/cpp # Device detection & exploits
│   │   ├── patcher.h/cpp       # Component patching
│   │   ├── ipsw.h/cpp          # IPSW downloading
│   │   ├── ipsw_downloader.h/cpp # Fragmentzip wrapper
│   │   ├── libbootkit/         # ATV3,2 booting
│   │   ├── libcbpatcher/       # Kernel patcher
│   │   ├── libiboot32patcher/  # iBoot32 patcher
│   │   ├── libxpwntool/        # Crypto/decryption
│   │   └── libfragmentzip/     # Partial IPSW download
│   └── gui/                    # Qt GUI
│       ├── CMakeLists.txt
│       ├── main.cpp
│       ├── mainwindow.h/cpp    # Main window
│       ├── deviceicon.h/cpp    # Device icon widget
│       └── dfuhelper.h/cpp     # DFU instructions dialog
└── resources/                  # Bundled resources (not in repo)
    ├── icons/
    ├── keys/
    └── payloads/
```

## Key Differences from macOS Version

| Aspect | macOS (Original) | Windows (Qt Port) |
|--------|------------------|-------------------|
| GUI Framework | AppKit/Cocoa | Qt6 Widgets |
| Language | Objective-C | C++17 |
| Build System | Xcode | CMake |
| Dependencies | Bundled .dylib | vcpkg / system libs |
| Threading | GCD | Qt Concurrent / std::thread |
| File Paths | ~/Documents/Blackb0x | %USERPROFILE%\Documents\Blackb0x |

## Resources Required

The following resources must be placed in the `resources/` directory (not included in repo due to size/licensing):

### Firmware Keys (`resources/keys/`)
- `AppleTV2,1_10B329a.keys`
- `AppleTV3,1_10B329a.keys`
- `AppleTV3,2_10B329a.keys`

Format:
```
iBSS:iv:key
iBEC:iv:key
Kernelcache:iv:key
RestoreRamdisk:iv:key
```

### Payloads (`resources/`)
- `ssh.tar` - SSH binaries
- `RamdiskBins.tar` - Ramdisk utilities
- `ATV-Cydia.tgz` - Cydia package manager
- `Debs.tar` - Compatibility packages
- `p0sixspwn.tgz` - p0sixspwn untether (ATV2)
- `tihmstar-untether.tar` - etasonATV untether (ATV3)
- `rtbuddyd.bin` - Tethered boot daemon
- Various plist/config files

### Icons (`resources/icons/`)
- `atv-icon.png` - Apple TV icon (128x128)
- `remote.png` - Apple TV remote image

## Usage

1. Connect Apple TV via USB (micro-USB for ATV2/3)
2. Plug in power cable
3. Launch Blackb0x
4. Select your device
5. Put device in DFU mode:
   - Hold **MENU + DOWN** until LED flashes rapidly
6. Click **"Install Jailbreak"** or **"Tethered Boot"**
7. Wait for completion (5-10 minutes)
8. Connect to TV and wait for Kodi to appear

## Credits

Original Blackb0x by **NSSpiral** (spiral)
- nyan_satan - libbootkit
- dora2ios - iBSS loader for AppleTV3,1
- tihmstar - etasonATV untether
- zzanehip - CBPatcher, iBoot32Patcher, xpwntool updates
- axi0mX - checkm8 exploit
- synackuk - checkm8-A5
- p0sixninja - SHAtter exploit

## License

GPL-3.0 - See LICENSE file for details.

## Troubleshooting

### "Failed to connect to device"
- Ensure Apple TV is in DFU mode (LED flashing rapidly)
- Try different USB port/cable
- Run as Administrator (required for USB access)

### "Exploit failed"
- For ATV3,1 (A1427): Requires checkm8-A5 via Arduino first
- For ATV3,2 (A1469): Ensure checkm8 payload matches CPID 0x8947
- For ATV2,1 (A1378): SHAtter exploit requires precise timing

### "Missing keys"
- Firmware keys must be placed in `resources/keys/`
- Keys are device and build specific

### Build errors
- Ensure vcpkg is properly installed and `VCPKG_ROOT` is set
- Run `vcpkg integrate install` for Visual Studio integration
- Check that all dependencies are installed for x64-windows triplet

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Submit a pull request

## Support

- Discord: [r/Jailbreak](https://discord.gg/jb)
- Issues: [GitHub Issues](https://github.com/zevrochon-hash/Blackb0x/issues)
# Trigger workflow
