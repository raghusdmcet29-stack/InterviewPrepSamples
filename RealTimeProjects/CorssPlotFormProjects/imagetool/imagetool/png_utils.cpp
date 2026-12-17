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
