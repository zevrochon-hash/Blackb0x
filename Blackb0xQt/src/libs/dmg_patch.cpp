#include "dmg_patch.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <zlib.h>

#include <abstractfile.h>
#include <dmg/dmglib.h>
#include <hfs/hfslib.h>
#include <xpwn/libxpwn.h>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

#ifdef _WIN32
std::wstring utf8ToWide(const std::string& s) {
    if (s.empty()) return std::wstring();
    int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring out((size_t)len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &out[0], len);
    return out;
}

FILE* openFile(const std::string& path, const wchar_t* mode) {
    return _wfopen(utf8ToWide(path).c_str(), mode);
}
#else
FILE* openFile(const std::string& path, const char* mode) {
    return fopen(path.c_str(), mode);
}
#endif

FILE* openRead(const std::string& path) {
#ifdef _WIN32
    return openFile(path, L"rb");
#else
    return openFile(path, "rb");
#endif
}

FILE* openWrite(const std::string& path) {
#ifdef _WIN32
    return openFile(path, L"wb");
#else
    return openFile(path, "wb");
#endif
}

void deleteFile(const std::string& path) {
#ifdef _WIN32
    _wremove(utf8ToWide(path).c_str());
#else
    std::remove(path.c_str());
#endif
}

FILE* openReadWrite(const std::string& path) {
#ifdef _WIN32
    return openFile(path, L"rb+");
#else
    return openFile(path, "rb+");
#endif
}

bool readFile(const std::string& path, std::vector<unsigned char>& out) {
    FILE* f = openRead(path);
    if (!f) return false;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return false; }
    long size = ftell(f);
    if (size < 0) { fclose(f); return false; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return false; }
    out.resize((size_t)size);
    size_t got = size > 0 ? fread(out.data(), 1, (size_t)size, f) : 0;
    fclose(f);
    return got == (size_t)size;
}

bool isGzip(const std::vector<unsigned char>& data) {
    return data.size() >= 2 && data[0] == 0x1f && data[1] == 0x8b;
}

bool gunzip(const std::vector<unsigned char>& in, std::vector<unsigned char>& out) {
    z_stream strm;
    memset(&strm, 0, sizeof(strm));
    if (inflateInit2(&strm, 15 + 32) != Z_OK) return false;

    strm.next_in = const_cast<Bytef*>(in.data());
    strm.avail_in = (uInt)in.size();

    unsigned char buffer[1 << 16];
    int ret;
    do {
        strm.next_out = buffer;
        strm.avail_out = sizeof(buffer);
        ret = inflate(&strm, Z_NO_FLUSH);
        size_t have = sizeof(buffer) - strm.avail_out;
        if (have) out.insert(out.end(), buffer, buffer + have);
    } while (ret == Z_OK);

    inflateEnd(&strm);
    return ret == Z_STREAM_END;
}

long long parseOctal(const unsigned char* field, size_t length) {
    char buffer[32];
    size_t i = 0;
    while (i < length && i + 1 < sizeof(buffer) && field[i] != '\0') {
        buffer[i] = (char)field[i];
        i++;
    }
    buffer[i] = '\0';
    return i ? strtoll(buffer, nullptr, 8) : 0;
}

bool hfsPathExists(Volume* volume, const std::string& path) {
    HFSPlusCatalogRecord* record =
        getRecordFromPath(path.c_str(), volume, nullptr, nullptr);
    if (!record) return false;
    free(record);
    return true;
}

// Create every component of `path`, parent directories first.
bool ensureFolderPath(Volume* volume, const std::string& path) {
    std::string current;
    size_t start = 0;
    while (start <= path.size()) {
        size_t slash = path.find('/', start);
        std::string part = path.substr(
            start, slash == std::string::npos ? std::string::npos : slash - start);
        if (!part.empty()) {
            if (!current.empty()) current += '/';
            current += part;
            if (!hfsPathExists(volume, current)) {
                if (!newFolder(current.c_str(), volume)) return false;
            }
        }
        if (slash == std::string::npos) break;
        start = slash + 1;
    }
    return true;
}

bool addMemoryFile(Volume* volume, const std::vector<unsigned char>& data,
                   const std::string& dest) {
    static unsigned char emptyByte = 0;
    std::vector<unsigned char> copy;
    if (!data.empty()) copy = data;
    void* pointer = copy.empty() ? (void*)&emptyByte : (void*)copy.data();
    AbstractFile* file = createAbstractFileFromMemory(&pointer, copy.size());
    if (!file) return false;
    return add_hfs(volume, file, dest.c_str()) == TRUE;
}

bool addHostFile(Volume* volume, const std::string& source,
                 const std::string& dest, std::string* error) {
    std::vector<unsigned char> data;
    if (!readFile(source, data)) {
        if (error) *error = "cannot read " + source;
        return false;
    }
    if (!addMemoryFile(volume, data, dest)) {
        if (error) *error = "cannot add " + dest + " to ramdisk";
        return false;
    }
    return true;
}

bool extractTar(Volume* volume, const std::vector<unsigned char>& tar,
                const std::string& prefix, std::string* error) {
    size_t offset = 0;
    while (offset + 512 <= tar.size()) {
        const unsigned char* header = tar.data() + offset;
        if (header[0] == '\0') break;  // end-of-archive marker

        char nameField[101];
        memcpy(nameField, header, 100);
        nameField[100] = '\0';

        char prefixField[156];
        memcpy(prefixField, header + 345, 155);
        prefixField[155] = '\0';

        char linkField[101];
        memcpy(linkField, header + 157, 100);
        linkField[100] = '\0';

        char type = (char)header[156];
        long long size = parseOctal(header + 124, 12);
        unsigned mode = (unsigned)parseOctal(header + 100, 8);
        unsigned uid = (unsigned)parseOctal(header + 108, 8);
        unsigned gid = (unsigned)parseOctal(header + 116, 8);

        if (size < 0) size = 0;
        size_t next = offset + 512 + (((size_t)size + 511) / 512) * 512;

        bool ustar = memcmp(header + 257, "ustar", 5) == 0;
        std::string name = (ustar && prefixField[0])
                               ? std::string(prefixField) + "/" + nameField
                               : std::string(nameField);
        if (name.compare(0, 2, "./") == 0) name = name.substr(2);
        while (!name.empty() && name.back() == '/') name.pop_back();

        // pax/global/long-name metadata records are not needed: every member
        // in the bundled payloads has a plain ustar name.
        if (name.empty() || type == 'x' || type == 'g' || type == 'L' ||
            type == 'K') {
            offset = next;
            continue;
        }

        std::string dest = prefix.empty() ? name : prefix + "/" + name;

        size_t slash = dest.rfind('/');
        if (slash != std::string::npos &&
            !ensureFolderPath(volume, dest.substr(0, slash))) {
            if (error) *error = "cannot create directory for " + dest;
            return false;
        }

        if (type == '5') {  // directory
            if (!ensureFolderPath(volume, dest)) {
                if (error) *error = "cannot create directory " + dest;
                return false;
            }
        } else if (type == '2') {  // symbolic link
            if (!makeSymlink(dest.c_str(), linkField, volume)) {
                removeFile(dest.c_str(), volume);
                if (!makeSymlink(dest.c_str(), linkField, volume)) {
                    if (error) *error = "cannot create symlink " + dest;
                    return false;
                }
            }
        } else if (type == '0' || type == '\0' || type == '7') {
            if ((size_t)size > tar.size() - offset - 512) {
                if (error) *error = "truncated tar entry " + dest;
                return false;
            }
            std::vector<unsigned char> content;
            if (size > 0) {
                content.assign(tar.begin() + (ptrdiff_t)(offset + 512),
                               tar.begin() + (ptrdiff_t)(offset + 512 + size));
            }
            if (!addMemoryFile(volume, content, dest)) {
                if (error) *error = "cannot add " + dest + " to ramdisk";
                return false;
            }
        } else {
            offset = next;
            continue;  // hardlinks/devices are not present in the payloads
        }

        chmodFile(dest.c_str(), (int)mode, volume);
        chownFile(dest.c_str(), uid, gid, volume);

        offset = next;
    }
    return true;
}

bool loadTar(const std::string& path, bool gzipped,
             std::vector<unsigned char>& out, std::string* error) {
    if (!readFile(path, out)) {
        if (error) *error = "cannot read " + path;
        return false;
    }
    if (gzipped || isGzip(out)) {
        std::vector<unsigned char> raw;
        if (!gunzip(out, raw)) {
            if (error) *error = "cannot decompress " + path;
            return false;
        }
        out.swap(raw);
    }
    return true;
}

bool extractTarFile(Volume* volume, const std::string& path,
                    const std::string& prefix, std::string* error) {
    std::vector<unsigned char> tar;
    if (!loadTar(path, false, tar, error)) return false;
    return extractTar(volume, tar, prefix, error);
}

}  // namespace

namespace RamdiskPatcher {

bool build(const std::string& inputDmg,
           const std::string& outputDmg,
           const std::string& resourcesDir,
           bool ssh,
           const std::vector<BundleFile>& bundleFiles,
           std::string* error) {
    init_libxpwn();

    const std::string rawPath = outputDmg + ".raw";

    // 1. Unpack the UDIF container to a raw HFS+ image.
    FILE* input = openRead(inputDmg);
    if (!input) {
        if (error) *error = "cannot open " + inputDmg;
        return false;
    }
    AbstractFile* inputAbstract = createAbstractFileFromFile(input);
    FILE* rawFile = openWrite(rawPath);
    if (!rawFile) {
        inputAbstract->close(inputAbstract);
        if (error) *error = "cannot create " + rawPath;
        return false;
    }
    AbstractFile* rawAbstract = createAbstractFileFromFile(rawFile);

    // extractDmg() closes both AbstractFile objects.
    extractDmg(inputAbstract, rawAbstract, -1);

    if (FILE* probe = openRead(rawPath)) {
        fseek(probe, 0, SEEK_END);
        long rawSize = ftell(probe);
        fclose(probe);
        if (rawSize <= 0) {
            deleteFile(rawPath);
            if (error) *error = "ramdisk does not contain an HFS+ partition";
            return false;
        }
    } else {
        if (error) *error = "cannot reopen extracted ramdisk";
        return false;
    }

    // 2. Open the HFS+ volume for writing.
    FILE* rw = openReadWrite(rawPath);
    if (!rw) {
        deleteFile(rawPath);
        if (error) *error = "cannot open raw ramdisk for writing";
        return false;
    }
    io_func* io = IOFuncFromAbstractFile(createAbstractFileFromFile(rw));
    Volume* volume = openVolume(io);
    if (!volume) {
        CLOSE(io);
        deleteFile(rawPath);
        if (error) *error = "cannot open HFS+ volume inside ramdisk";
        return false;
    }

    bool ok = true;
    std::string failure;

    // 3. Grow the volume (hdiutil resize -size 40MB/60MB).
    uint64_t currentSize = (uint64_t)volume->volumeHeader->totalBlocks *
                           (uint64_t)volume->volumeHeader->blockSize;
    uint64_t requestedSize = (ssh ? 40ull : 60ull) * 1024ull * 1024ull;
    if (requestedSize > currentSize) {
        grow_hfs(volume, requestedSize);
    }

    if (!ensureFolderPath(volume, "files")) {
        ok = false;
        failure = "cannot create files/ directory in ramdisk";
    }

    if (ok) {
        ok = extractTarFile(volume, resourcesDir + "/ssh.tar", "", &failure);
    }
    if (ok) {
        ok = extractTarFile(volume, resourcesDir + "/RamdiskBins.tar", "",
                            &failure);
    }

    if (ok && !ssh) {
        if (!ensureFolderPath(volume, "files/cydia") ||
            !ensureFolderPath(volume, "files/p0sixspwn") ||
            !ensureFolderPath(volume, "files/etasonATV")) {
            ok = false;
            failure = "cannot create payload directories in ramdisk";
        }
        if (ok) {
            ok = extractTarFile(volume, resourcesDir + "/ATV-Cydia.tgz",
                                "files/cydia", &failure);
        }
        if (ok) {
            ok = extractTarFile(volume, resourcesDir + "/Debs.tar", "files",
                                &failure);
        }
        if (ok) {
            ok = extractTarFile(volume, resourcesDir + "/p0sixspwn.tgz",
                                "files/p0sixspwn", &failure);
        }
        if (ok) {
            ok = extractTarFile(volume, resourcesDir + "/tihmstar-untether.tar",
                                "files/etasonATV", &failure);
        }
    }

    // 4. Copy loose resource files (the old moveFileFromBundle calls).
    for (size_t i = 0; ok && i < bundleFiles.size(); i++) {
        ok = addHostFile(volume, bundleFiles[i].sourcePath,
                         bundleFiles[i].hfsPath, &failure);
    }

    // 5. ssh.tar is kept at the volume root for post-install scripts.
    if (ok) {
        ok = addHostFile(volume, resourcesDir + "/ssh.tar", "ssh.tar",
                         &failure);
    }

    closeVolume(volume);
    CLOSE(io);

    if (!ok) {
        deleteFile(rawPath);
        if (error) *error = failure.empty() ? "ramdisk patching failed" : failure;
        return false;
    }

    // 6. Wrap the modified HFS+ image back into a UDIF (DMG).
    FILE* rawRead = openRead(rawPath);
    if (!rawRead) {
        deleteFile(rawPath);
        if (error) *error = "cannot reopen raw ramdisk for packaging";
        return false;
    }
    AbstractFile* rawIn = createAbstractFileFromFile(rawRead);

    FILE* dmgOut = openWrite(outputDmg);
    if (!dmgOut) {
        rawIn->close(rawIn);
        deleteFile(rawPath);
        if (error) *error = "cannot create " + outputDmg;
        return false;
    }
    AbstractFile* dmgAbstract = createAbstractFileFromFile(dmgOut);

    // buildDmg() closes both AbstractFile objects and the volume it opens.
    bool built = buildDmg(rawIn, dmgAbstract, 512) == TRUE;

    deleteFile(rawPath);

    if (!built) {
        deleteFile(outputDmg);
        if (error) *error = "failed to create patched DMG";
        return false;
    }
    return true;
}

}  // namespace RamdiskPatcher
