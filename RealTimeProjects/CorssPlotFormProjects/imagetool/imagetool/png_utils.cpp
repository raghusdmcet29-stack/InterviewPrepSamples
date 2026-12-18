//
//  png_utils.cpp
//  imagetool
//
//  Implementations of the functions declared in png_utils.hpp.

#include "png_utils.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <zlib.h>

// Combines 4 bytes into one 32-bit number, most significant byte first.
std::uint32_t readBigEndian32(const std::vector<unsigned char>& bytes, std::size_t pos) {
    return (std::uint32_t(bytes[pos])     << 24)
         | (std::uint32_t(bytes[pos + 1]) << 16)
         | (std::uint32_t(bytes[pos + 2]) << 8)
         |  std::uint32_t(bytes[pos + 3]);
}

// Checks the 8-byte PNG signature at the start of the file.
bool isValidPng(const std::vector<unsigned char>& bytes) {
    const unsigned char signature[8] = {137, 80, 78, 71, 13, 10, 26, 10};

    if (bytes.size() < 8) {
        return false;
    }
    for (int i = 0; i < 8; i++) {
        if (bytes[i] != signature[i]) {
            return false;
        }
    }
    return true;
}

// Reads the length and name of the chunk that starts at 'pos'.
bool readChunkHeader(const std::vector<unsigned char>& bytes, std::size_t pos,
                     std::uint32_t& length, std::string& name) {
    // A chunk header is 8 bytes: 4 for the length and 4 for the name.
    if (bytes.size() < pos + 8) {
        return false;
    }
    length = readBigEndian32(bytes, pos);
    name.assign(bytes.begin() + pos + 4, bytes.begin() + pos + 8);
    return true;
}

// Prints the name and length of every chunk, from IHDR to IEND.
void printAllChunks(const std::vector<unsigned char>& bytes) {
    std::size_t pos = 8;  // first chunk starts after the 8-byte signature

    while (true) {
        std::uint32_t length = 0;
        std::string name;

        if (!readChunkHeader(bytes, pos, length, name)) {
            break;
        }

        std::cout << name << " length " << length << "\n";

        if (name == "IEND") {
            break;
        }

        // Each chunk is length + 12 bytes: 4 length, 4 name, data, 4 CRC.
        pos += length + 12;
    }
}

// Reads the whole file into memory as raw bytes.
std::vector<unsigned char> readWholeFile(const char* path) {
    std::ifstream file(path, std::ios::binary);
    return std::vector<unsigned char>(std::istreambuf_iterator<char>(file),
                                      std::istreambuf_iterator<char>());
}

// Joins the data of every IDAT chunk, in file order.
// The result is still compressed.
std::vector<unsigned char> collectIdatData(const std::vector<unsigned char>& bytes) {
    std::vector<unsigned char> stream;
    std::size_t pos = 8;

    while (true) {
        std::uint32_t length = 0;
        std::string name;

        if (!readChunkHeader(bytes, pos, length, name)) {
            break;
        }

        // If the data would run past the end of the file, the file is damaged.
        if (pos + 8 + length > bytes.size()) {
            break;
        }

        if (name == "IDAT") {
            // Data starts 8 bytes into the chunk and is 'length' bytes long.
            stream.insert(stream.end(),
                          bytes.begin() + pos + 8,
                          bytes.begin() + pos + 8 + length);
        }

        if (name == "IEND") {
            break;
        }

        pos += length + 12;
    }

    return stream;
}

// The first byte of a zlib stream: its low 4 bits are 8 for deflate.
bool isDeflateStream(const std::vector<unsigned char>& stream) {
    if (stream.size() < 2) {
        return false;
    }
    return (stream[0] & 0x0F) == 8;
}

// Decompresses zlib data into a buffer of exactly 'expectedSize' bytes.
std::vector<unsigned char> decompressStream(const std::vector<unsigned char>& stream,
                                            std::size_t expectedSize, bool& ok) {
    std::vector<unsigned char> out(expectedSize);
    uLongf outLen = static_cast<uLongf>(expectedSize);

    int rc = uncompress(out.data(), &outLen, stream.data(),
                        static_cast<uLong>(stream.size()));

    ok = (rc == Z_OK);
    out.resize(outLen);
    return out;
}

// Filter type 1: each byte gets the byte 'bpp' positions to its left, added back.
void unfilterSub(std::vector<unsigned char>& row, std::size_t bpp) {
    for (std::size_t i = bpp; i < row.size(); i++) {
        row[i] = static_cast<unsigned char>(row[i] + row[i - bpp]);
    }
}

// Filter type 2: each byte gets the byte at the same position in the row above.
void unfilterUp(std::vector<unsigned char>& row, const std::vector<unsigned char>& prev) {
    for (std::size_t i = 0; i < row.size(); i++) {
        row[i] = static_cast<unsigned char>(row[i] + prev[i]);
    }
}

// Turns RGB or RGBA pixels into gray. Gray images are left unchanged.
void toGrayscale(std::vector<unsigned char>& image, int channels) {
    if (channels < 3) {
        return;
    }

    for (std::size_t i = 0; i + 2 < image.size(); i += channels) {
        int r = image[i];
        int g = image[i + 1];
        int b = image[i + 2];

        unsigned char gray = static_cast<unsigned char>((77 * r + 150 * g + 29 * b) >> 8);

        image[i]     = gray;
        image[i + 1] = gray;
        image[i + 2] = gray;
    }
}

// Reads a PNG file and fills 'img' with its unfiltered pixels.
bool decodePng(const std::string& path, Image& img) {
    auto bytes = readWholeFile(path.c_str());
    if (bytes.size() < 26 || !isValidPng(bytes)) return false;

    img.width  = readBigEndian32(bytes, 16);  // IHDR width
    img.height = readBigEndian32(bytes, 20);  // IHDR height
    if (img.width == 0 || img.height == 0 ||
        img.width > maxSide || img.height > maxSide) return false;
    if (bytes[24] != 8) return false;  // bit depth must be 8

    switch (bytes[25]) {               // color type
        case 0: img.channels = 1; break;
        case 2: img.channels = 3; break;
        case 4: img.channels = 2; break;
        case 6: img.channels = 4; break;
        default: return false;
    }

    auto idat = collectIdatData(bytes);
    if (!isDeflateStream(idat)) return false;

    // Each row is 1 filter-type byte followed by the pixel bytes.
    std::size_t rowBytes = 1 + static_cast<std::size_t>(img.width) * img.channels;
    std::size_t expected = static_cast<std::size_t>(img.height) * rowBytes;

    bool ok = false;
    auto raw = decompressStream(idat, expected, ok);
    if (!ok || raw.size() != expected) return false;

    // Undo the filters row by row, keeping only the pixel bytes.
    std::size_t dataBytes = rowBytes - 1;
    std::vector<unsigned char> prevRow(dataBytes, 0);
    img.pixels.clear();
    img.pixels.reserve(static_cast<std::size_t>(img.height) * dataBytes);

    for (std::uint32_t r = 0; r < img.height; r++) {
        std::size_t start = static_cast<std::size_t>(r) * rowBytes;
        int type = raw[start];
        if (type > 4) return false;  // only filter types 0 to 4 exist

        std::vector<unsigned char> row(raw.begin() + start + 1,
                                       raw.begin() + start + rowBytes);
        if (type == 1)      unfilterSub(row, img.channels);
        else if (type == 2) unfilterUp(row, prevRow);
        else if (type == 3) unfilterAverage(row, prevRow, img.channels);
        else if (type == 4) unfilterPaeth(row, prevRow, img.channels);
        // type 0 (none) needs no change

        img.pixels.insert(img.pixels.end(), row.begin(), row.end());
        prevRow = row;  // the unfiltered row becomes "above" for the next row
    }
    return true;
}

// Size of two images side by side. No height restriction: the taller one sets the height.
bool computeHorizontalSize(std::uint32_t w1, std::uint32_t h1,
                           std::uint32_t w2, std::uint32_t h2,
                           std::uint32_t& outW, std::uint32_t& outH) {
    if (w1 > maxSide - w2) return false;  // total width must stay within the limit
    outW = w1 + w2;
    outH = (h1 > h2) ? h1 : h2;
    return true;
}

// Paeth predictor: picks whichever of left (a), above (b), or upper-left (c)
// is closest to the estimate a + b - c.
static int paethPredictor(int a, int b, int c) {
    int p  = a + b - c;
    int pa = std::abs(p - a);
    int pb = std::abs(p - b);
    int pc = std::abs(p - c);
    if (pa <= pb && pa <= pc) return a;
    if (pb <= pc) return b;
    return c;
}

// Filter type 3: each byte gets the average of the left byte and the byte above.
void unfilterAverage(std::vector<unsigned char>& row, const std::vector<unsigned char>& prevRow, std::size_t bpp) {
    for (std::size_t i = 0; i < row.size(); i++) {
        int left = (i >= bpp) ? row[i - bpp] : 0;  // 0 for the first pixel
        int up   = prevRow[i];
        row[i] = static_cast<unsigned char>(row[i] + ((left + up) >> 1));
    }
}

// Filter type 4: each byte gets the Paeth prediction from left, above, and upper-left.
void unfilterPaeth(std::vector<unsigned char>& row, const std::vector<unsigned char>& prevRow, std::size_t bpp) {
    for (std::size_t i = 0; i < row.size(); i++) {
        int a = (i >= bpp) ? row[i - bpp] : 0;       // left
        int b = prevRow[i];                          // above
        int c = (i >= bpp) ? prevRow[i - bpp] : 0;   // upper-left
        row[i] = static_cast<unsigned char>(row[i] + paethPredictor(a, b, c));
    }
}
