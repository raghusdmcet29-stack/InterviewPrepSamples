//
//  main.cpp
//  imagetool
//
//  Created by Anussha on 16/12/26.
//

#include <iostream>
#include <vector>
#include "png_utils.hpp"
#include "Merge.hpp"

int main(int argc, char* argv[]) {
    // At least two inputs and one output: imagetool <a.png> <b.png> [more.png ...] <out.png>
    if (argc < 4) {
        std::cout << "usage: imagetool <a.png> <b.png> [more.png ...] <out.png>\n";
        return 1;
    }

    int outIndex = argc - 1;  // the last argument is the output

    // Step 1: check every input is a PNG before decoding anything.
    for (int i = 1; i < outIndex; i++) {
        auto bytes = readWholeFile(argv[i]);
        if (!isValidPng(bytes)) {
            std::cout << "not a PNG: " << argv[i] << "\n";
            return 1;
        }
    }

    // Step 2: decode every input into the list.
    std::vector<Image> images;
    for (int i = 1; i < outIndex; i++) {
        Image img;
        if (!decodePng(argv[i], img)) {
            std::cout << "cannot decode: " << argv[i] << "\n";
            return 1;
        }
        images.push_back(img);
    }

    // Step 3: merge left to right and save the PNG.
    if (!mergeRow(images, argv[outIndex])) {
        std::cout << "cannot write " << argv[outIndex] << "\n";
        return 1;
    }

    std::cout << "saved " << argv[outIndex] << "\n";
    return 0;
}
