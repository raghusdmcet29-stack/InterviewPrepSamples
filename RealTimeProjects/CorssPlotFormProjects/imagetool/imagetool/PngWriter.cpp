//
//  PngWriter.cpp
//  imagetool
//
//  Created by Anussha on 18/12/26.
//

#include "PngWriter.hpp"
#include <cstdio>
#include <zlib.h>  // compress2 (compression) and crc32 (checksums) come from zlib

// A PNG file is a fixed 8-byte signature followed by a list of chunks.
// Each chunk has this layout:
//
//   [4 bytes] length of the data        (big-endian)
//   [4 bytes] chunk type, e.g. "IHDR"
//   [n bytes] the data itself
//   [4 bytes] CRC of the type and data  (big-endian)
//
// This file writes three chunks: IHDR (the image header), IDAT (the pixels),
// and IEND (the end marker).

// Adds a 32-bit number to 'out', most significant byte first.
// PNG stores all multi-byte numbers in this order (big-endian).
static void appendBigEndian32(std::vector<unsigned char>& out, std::uint32_t value) {
    out.push_back((value >> 24) & 0xFF);  // highest 8 bits
    out.push_back((value >> 16) & 0xFF);
    out.push_back((value >> 8) & 0xFF);
    out.push_back(value & 0xFF);          // lowest 8 bits
}

// Adds one complete chunk to 'out': length, type, data, then CRC.
// 'type' is always 4 letters, such as "IHDR".
static void appendChunk(std::vector<unsigned char>& out, const char* type,
                        const std::vector<unsigned char>& data) {
    // 1. The length counts only the data, not the type or the CRC.
    appendBigEndian32(out, static_cast<std::uint32_t>(data.size()));

    // 2. Build one list holding the type followed by the data.
    //    The CRC is calculated over this list, as the PNG format requires.
    std::vector<unsigned char> typeAndData(type, type + 4);
    typeAndData.insert(typeAndData.end(), data.begin(), data.end());

    // 3. Copy the type and data into the output.
    out.insert(out.end(), typeAndData.begin(), typeAndData.end());

    // 4. Calculate the CRC with zlib's crc32 and append it.
    //    The first argument (0) is the starting value for a new checksum.
    uLong crc = crc32(0L, typeAndData.data(), static_cast<uInt>(typeAndData.size()));
    appendBigEndian32(out, static_cast<std::uint32_t>(crc));
}

bool writePng(const std::string& path, std::uint32_t width, std::uint32_t height,
              const std::vector<unsigned char>& rgb) {
    // A picture needs at least one pixel in each direction.
    if (width == 0 || height == 0) return false;

    // Each pixel is 3 bytes, so one row is width * 3 bytes.
    // Check the input size matches, so we never read past the end of 'rgb'.
    const std::size_t rowBytes = static_cast<std::size_t>(width) * 3;
    if (rgb.size() != rowBytes * height) return false;

    // Step 1: build the raw data PNG expects.
    // Every row starts with a "filter type" byte. The value 0 means "no filter",
    // so the row's pixel bytes are stored exactly as they are.
    std::vector<unsigned char> raw;
    raw.reserve((rowBytes + 1) * height);
    for (std::uint32_t y = 0; y < height; y++) {
        raw.push_back(0);  // filter type 0: none
        raw.insert(raw.end(),
                   rgb.begin() + y * rowBytes,
                   rgb.begin() + (y + 1) * rowBytes);
    }

    // Step 2: compress the raw data with zlib. The result is the IDAT data.
    //    compressBound tells us the largest size the compressed data can be,
    //    so the output buffer is big enough.
    uLongf zLen = compressBound(static_cast<uLong>(raw.size()));
    std::vector<unsigned char> z(zLen);
    if (compress2(z.data(), &zLen, raw.data(), static_cast<uLong>(raw.size()),
                  Z_DEFAULT_COMPRESSION) != Z_OK) {
        return false;
    }
    z.resize(zLen);  // shrink the buffer to the real compressed size

    // Step 3: start the file with the 8-byte signature.
    // These bytes let any reader confirm the file is a PNG.
    std::vector<unsigned char> file = {137, 80, 78, 71, 13, 10, 26, 10};

    // Step 4: build the IHDR data, which describes the image.
    std::vector<unsigned char> ihdr;
    appendBigEndian32(ihdr, width);   // image width
    appendBigEndian32(ihdr, height);  // image height
    ihdr.push_back(8);  // bit depth: 8 bits per channel
    ihdr.push_back(2);  // color type 2: RGB (3 channels)
    ihdr.push_back(0);  // compression method: must be 0 (zlib)
    ihdr.push_back(0);  // filter method: must be 0
    ihdr.push_back(0);  // interlace: 0 means none

    // Step 5: add the three chunks in order.
    appendChunk(file, "IHDR", ihdr);  // header first
    appendChunk(file, "IDAT", z);     // then the compressed pixels
    appendChunk(file, "IEND", {});    // IEND has no data and marks the end

    // Step 6: write everything to disk in one call.
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    std::size_t written = std::fwrite(file.data(), 1, file.size(), f);
    std::fclose(f);
    return written == file.size();
}
