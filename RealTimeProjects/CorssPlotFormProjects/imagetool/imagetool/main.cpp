//
//  main.cpp
//  imagetool
//
//  Created by Anussha on 16/12/26.
//

#include <cstdint>
#include <iostream>
#include <vector>

#include "png_utils.hpp"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cout << "usage: imagetool <file.png>\n";
        return 1;
    }

    // Read only the first 24 bytes of the file:
    // signature (0-7), chunk length (8-11), chunk name (12-15), width (16-19), height (20-23).
    auto bytes = readFirstBytes(argv[1], 24);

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

    const std::uint32_t maxSide = 16384;
    if (width > maxSide || height > maxSide) {
        std::cout << "invalid PNG: width or height is larger than " << maxSide << "\n";
        return 1;
    }

    std::cout << "valid PNG, size: " << width << " x " << height << "\n";
    return 0;
}
