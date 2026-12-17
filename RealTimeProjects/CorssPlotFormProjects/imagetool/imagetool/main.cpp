//
//  main.cpp
//  imagetool
//
//  Created by Anussha on 16/12/26.
//

#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>
#include "png_utils.hpp"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cout << "usage: imagetool <file.png>\n";
        return 1;
    }

    // Read only the first 24 bytes: signature, chunk header, width and height.
    auto bytes = readFirstBytes(argv[1], 24);

    if (bytes.size() >= 24 && isValidPng(bytes)) {
        
        // Width is stored at byte 16, as 4 big-endian bytes (16, 17, 18, 19).
        std::uint32_t width  = readBigEndian32(bytes, 16);
        
        // Height is stored right after the width, at byte 20 (20, 21, 22, 23).
        std::uint32_t height = readBigEndian32(bytes, 20);
        std::cout << "valid PNG, size: " << width << " x " << height << "\n";
    } else {
        std::cout << "not a PNG or cannot read " << argv[1] << "\n";
        return 1;
    }

    return 0;
}
