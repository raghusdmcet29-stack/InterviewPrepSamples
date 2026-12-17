//
//  main.cpp
//  imagetool
//
//  Created by Anussha on 16/12/26.
//

#include <cstdint>
#include <iostream>
#include <vector>
#include <cstdio>
#include "png_utils.hpp"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cout << "usage: imagetool <file.png>\n";
        return 1;
    }

    // Read the whole file so we can walk through all of its chunks.
    auto bytes = readWholeFile(argv[1]);

    // The header needs at least 24 bytes: signature, chunk header, width and height.
    if (bytes.size() < 24) {
        std::cout << "invalid PNG: file is too short or cannot be read\n";
        return 1;
    }

    if (!isValidPng(bytes)) {
        std::cout << "not a PNG\n";
        return 1;
    }

    // Width is stored at byte 16, as 4 big-endian bytes (16, 17, 18, 19).
    std::uint32_t width  = readBigEndian32(bytes, 16);

    // Height is stored right after the width, at byte 20 (20, 21, 22, 23).
    std::uint32_t height = readBigEndian32(bytes, 20);

    if (width == 0 || height == 0) {
        std::cout << "invalid PNG: width or height is zero\n";
        return 1;
    }

    if (width > maxSide || height > maxSide) {
        std::cout << "invalid PNG: width or height is larger than " << maxSide << "\n";
        return 1;
    }

    std::cout << "valid PNG, size: " << width << " x " << height << "\n";

    // Walk through every chunk, starting at byte 8, and print each name and length.
    printAllChunks(bytes);
    
    std::vector<unsigned char> idat = collectIdatData(bytes);
    std::cout << "IDAT data total: " << idat.size() << " bytes\n";
    
    if (!idat.empty()) {
        printf("first byte: %02X\n", idat[0]);
        std::cout << (isDeflateStream(idat) ? "deflate: yes\n" : "deflate: no\n");
    }
    
    if (bytes[24] != 8) {
        std::cout << "only 8-bit PNGs are supported for now\n";
        return 1;
    }

    // Color type is at byte 25: 0 gray, 2 RGB, 4 gray+alpha, 6 RGBA.
    int channels = 0;
    switch (bytes[25]) {
        case 0: channels = 1; break;
        case 2: channels = 3; break;
        case 4: channels = 2; break;
        case 6: channels = 4; break;
    }

    std::size_t expected = static_cast<std::size_t>(height) * (1 + width * channels);
    bool ok = false;
    auto pixels = decompressStream(idat, expected, ok);

    std::cout << (ok ? "decompressed bytes: " : "decompress failed") ;
    if (ok) std::cout << pixels.size() << " (expected " << expected << ")";
    std::cout << "\n";

    return 0;
}
