//
//  png_utils.cpp
//  imagetool
//
//  Created by Anussha on 16/12/26.
//

// png_utils.cpp
// Implementations of the functions declared in png_utils.h.

#include "png_utils.hpp"            // Brings in the declarations, so this file knows the function signatures.
#include <fstream>
#include <string>
#include <zlib.h>

// Combines 4 bytes into one 32-bit number, most significant byte first.
std::uint32_t readBigEndian32(const std::vector<unsigned char>& bytes, std::size_t pos) {
    // Each byte is cast to uint32_t first, so the shift doesn't lose bits.
    // << 24 moves the first byte to the top 8 bits, << 16 the second, and so on.
    // | (bitwise OR) joins the four shifted values into one number.
    return (std::uint32_t(bytes[pos])     << 24)
         | (std::uint32_t(bytes[pos + 1]) << 16)
         | (std::uint32_t(bytes[pos + 2]) << 8)
         |  std::uint32_t(bytes[pos + 3]);      // The last byte needs no shift.
}

// Checks the 8-byte PNG signature.
bool isValidPng(const std::vector<unsigned char>& bytes) {
    // The signature every PNG starts with. const means it can't be changed.
    const unsigned char signature[8] = {137, 80, 78, 71, 13, 10, 26, 10};

    // A file shorter than 8 bytes can't contain the signature.
    // Checking this first also prevents reading past the end of the list.
    if (bytes.size() < 8) {
        return false;
    }

    // Compare each of the 8 bytes with the matching signature byte.
    for (int i = 0; i < 8; i++) {
        // A single mismatch means the file is not a PNG, so stop immediately.
        if (bytes[i] != signature[i]) {
            return false;
        }
    }

    // All 8 bytes matched.
    return true;
}

// Opens the file at 'path' and returns up to 'count' bytes from its start.
std::vector<unsigned char> readFirstBytes(const char* path, size_t count) {
    // ios::binary keeps the bytes exactly as stored, without changing line endings.
    std::ifstream file(path, std::ios::binary);

    std::vector<unsigned char> buffer(count);

    // Read up to 'count' bytes into the buffer.
    file.read(reinterpret_cast<char*>(buffer.data()), count);

    // gcount() is how many bytes were actually read. Trim the buffer if the file was shorter.
    buffer.resize(file.gcount());

    return buffer;
}

bool readChunkHeader(const std::vector<unsigned char>& bytes, std::size_t pos,
                     std::uint32_t& length, std::string& name) {
    // A chunk header needs 8 bytes: 4 for the length and 4 for the name.
    if (bytes.size() < pos + 8) {
        return false;
    }

    // The length is 4 big-endian bytes at 'pos'.
    length = readBigEndian32(bytes, pos);

    // The name is the next 4 bytes, read as letters.
    name.assign(bytes.begin() + pos + 4, bytes.begin() + pos + 8);

    return true;
}

void printAllChunks(const std::vector<unsigned char>& bytes) {
    std::size_t pos = 8;  // The first chunk starts right after the 8-byte signature.

    while (true) {
        std::uint32_t length = 0;
        std::string name;

        // Stop if there aren't enough bytes left for a chunk header.
        if (!readChunkHeader(bytes, pos, length, name)) {
            break;
        }

        std::cout << name << " length " << length << "\n";

        // Stop after IEND, the last chunk.
        if (name == "IEND") {
            break;
        }

        // Jump to the next chunk: length + 12 bytes for length, name and CRC.
        pos += length + 12;
    }
}


std::vector<unsigned char> readWholeFile(const char* path) {
    std::ifstream file(path, std::ios::binary);

    // Each istreambuf_iterator reads one byte at a time from the file.
    // The empty iterator at the end marks where reading stops.
    return std::vector<unsigned char>(std::istreambuf_iterator<char>(file),
                                      std::istreambuf_iterator<char>());
}

// Joins the data of every IDAT chunk, in file order, into one byte list.
// The result is the compressed image data, still not decompressed.
std::vector<unsigned char> collectIdatData(const std::vector<unsigned char>& bytes) {
    // The joined data. We add to the end each time we find an IDAT chunk.
    std::vector<unsigned char> stream;

    // Where the current chunk starts. The first chunk begins after the 8-byte signature.
    std::size_t pos = 8;

    while (true) {
        std::uint32_t length = 0;
        std::string name;

        // Read this chunk's length and name. If the bytes run out, stop.
        if (!readChunkHeader(bytes, pos, length, name)) {
            break;
        }

        // A chunk holds 'length' data bytes after its 8-byte header.
        // If that would run past the end of the file, the file is damaged, so stop.
        if (pos + 8 + length > bytes.size()) {
            break;
        }

        if (name == "IDAT") {
            // The data starts 8 bytes into the chunk (after the length and name)
            // and runs for 'length' bytes. Copy those bytes onto the end of 'stream'.
            stream.insert(stream.end(),
                          bytes.begin() + pos + 8,
                          bytes.begin() + pos + 8 + length);
        }

        // IEND is the last chunk, so there is nothing more to read.
        if (name == "IEND") {
            break;
        }

        // Move to the next chunk: the data length plus 12 bytes for length, name and CRC.
        pos += length + 12;
    }

    return stream;
}

// The first byte of a zlib stream: low 4 bits are the method, 8 means deflate.
bool isDeflateStream(const std::vector<unsigned char>& stream) {
    if (stream.size() < 2) {
        return false;
    }
    return (stream[0] & 0x0F) == 8;
}

std::vector<unsigned char> decompressStream(const std::vector<unsigned char>& stream,
                                            std::size_t expectedSize, bool& ok) {
    std::vector<unsigned char> out(expectedSize);
    uLongf outLen = static_cast<uLongf>(expectedSize);

    // uncompress() writes into 'out' and sets outLen to the number of bytes produced.
    int rc = uncompress(out.data(), &outLen, stream.data(),
                        static_cast<uLong>(stream.size()));

    ok = (rc == Z_OK);
    out.resize(outLen);
    return out;
}

void unfilterSub(std::vector<unsigned char>& row, std::size_t bpp) {
    // Start at the first byte of pixel 1. Pixel 0 has no pixel to its left, so it stays as is.
    for (std::size_t i = bpp; i < row.size(); i++) {
        // Add the byte 'bpp' positions back, which is the same channel of the pixel to the left.
        // The result wraps around at 256, which is what PNG expects.
        row[i] = static_cast<unsigned char>(row[i] + row[i - bpp]);
    }
}

void unfilterUp(std::vector<unsigned char>& row, const std::vector<unsigned char>& prev) {
    // Each byte gets the byte at the same position in the row above.
    // The result wraps around at 256, as PNG expects.
    for (std::size_t i = 0; i < row.size(); i++) {
        row[i] = static_cast<unsigned char>(row[i] + prev[i]);
    }
}

void toGrayscale(std::vector<unsigned char>& image, int channels) {
    // Gray images already have one value per pixel, so there's nothing to do.
    if (channels < 3) {
        return;
    }

    for (std::size_t i = 0; i + 2 < image.size(); i += channels) {
        int r = image[i];
        int g = image[i + 1];
        int b = image[i + 2];

        // Weighted average of the three colors, using whole numbers.
        unsigned char gray = static_cast<unsigned char>((77 * r + 150 * g + 29 * b) >> 8);

        // Set red, green and blue to the same gray value.
        image[i]     = gray;
        image[i + 1] = gray;
        image[i + 2] = gray;
    }
}

bool computeMarginSize(uint32_t width, uint32_t height,
                       uint32_t margin, MarginSize& out) {
    const uint32_t maxSide = 16384;  // use the name already in png_utils.hpp if it has one

    if (width == 0 || height == 0) return false;
    if (margin > maxSide) return false;

    // Each side gets the margin added, so the total adds 2 * margin.
    // Check for overflow before adding, using the limit above.
    if (width > maxSide - 2 * margin) return false;
    if (height > maxSide - 2 * margin) return false;

    out.width  = width  + 2 * margin;
    out.height = height + 2 * margin;
    return true;
}
