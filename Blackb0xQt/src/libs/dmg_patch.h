#pragma once

#include <string>
#include <vector>

// Native replacement for the macOS `hdiutil` + `tar` ramdisk workflow.
//
// A decrypted Apple TV restore ramdisk is a UDIF (DMG) containing an HFS+
// volume.  The original macOS implementation mounted that volume with
// hdiutil and extracted the payload tarballs with /usr/bin/tar.  This module
// performs the same operations entirely in-process using the vendored xpwn
// UDIF/HFS+ code, so it works on Windows (and Linux) without external tools.
namespace RamdiskPatcher {

struct BundleFile {
    // Path inside the HFS+ volume, e.g. "files/setup.sh".
    std::string hfsPath;
    // Path on the host filesystem to copy into the volume.
    std::string sourcePath;
};

// Build a patched DMG at `outputDmg` from the decrypted `inputDmg`.
//
// `resourcesDir` must contain ssh.tar, RamdiskBins.tar and (when ssh == false)
// ATV-Cydia.tgz, Debs.tar, p0sixspwn.tgz and tihmstar-untether.tar.
// `bundleFiles` are loose files copied into the image after the tarballs.
//
// Returns true on success; on failure `error` (if non-null) receives a
// human-readable message.
bool build(const std::string& inputDmg,
           const std::string& outputDmg,
           const std::string& resourcesDir,
           bool ssh,
           const std::vector<BundleFile>& bundleFiles,
           std::string* error);

}  // namespace RamdiskPatcher
