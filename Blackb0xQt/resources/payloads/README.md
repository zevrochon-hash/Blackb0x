# Payload Files for Blackb0x

This directory contains the payload files needed for jailbreaking Apple TV 2/3.

## Required Files

### Core Payloads (REQUIRED)
| File | Description | Source |
|------|-------------|--------|
| `ssh.tar` | OpenSSH binaries for ramdisk | Compile from openssh-portable |
| `RamdiskBins.tar` | Essential binaries for ramdisk | Various (dropbear, tar, gzip, etc.) |

### Jailbreak Payloads (for untethered jailbreak)
| File | Description | Source |
|------|-------------|--------|
| `ATV-Cydia.tgz` | Cydia package manager for Apple TV | https://github.com/nitoTV/ATV-Cydia |
| `Debs.tar` | Compatibility Debian packages | Various |
| `p0sixspwn.tgz` | p0sixspwn untether (Apple TV 2 only) | https://github.com/p0sixninja/p0sixspwn |
| `tihmstar-untether.tar` | etasonATV untether (Apple TV 3) | https://github.com/tihmstar/etasonATV |

### Tethered Boot
| File | Description | Source |
|------|-------------|--------|
| `rtbuddyd.bin` | Tethered boot daemon | Compile from rtbuddy source |

### Icons
| File | Description |
|------|-------------|
| `kodi.png` | Kodi app icon (64x64) |
| `nito.png` | nitoTV app icon (64x64) |

### Repository Configuration
| File | Description |
|------|-------------|
| `joshtv.list` | JoshTV Cydia repo |
| `pubkey.key` | Repository public key |
| `xbmc.list` | XBMC/Kodi repo |

### System Files
| File | Description |
|------|-------------|
| `blackb0x` | Post-install script |
| `com.blackb0x.postinstall.plist` | LaunchDaemon for post-install |
| `com.openssh.sshd.plist` | LaunchDaemon for SSH |
| `setup.sh` | First-boot setup script |
| `profile` | Shell profile |
| `fstab.atv` | Filesystem table |

## How to Obtain

1. **Compile from source** (recommended):
   - Most payloads can be compiled from their respective GitHub repositories
   - Use the original Blackb0x build scripts as reference

2. **Download from original release**:
   - Check https://github.com/NSSpiral/Blackb0x/releases
   - Extract payloads from the macOS release

3. **Community sources**:
   - r/Jailbreak Discord: https://discord.gg/jb
   - iOS CFW Guide: https://ios.cfw.guide/

## File Formats

All tar/tgz files should be standard GNU tar format.
Binary files should be compiled for ARMv7 (Apple TV 2/3 architecture).

## Legal Note

Some payload files may have licensing restrictions. Ensure you comply with all licenses when distributing.
The GPL-3.0 license of Blackb0x requires providing source code for modified components.
