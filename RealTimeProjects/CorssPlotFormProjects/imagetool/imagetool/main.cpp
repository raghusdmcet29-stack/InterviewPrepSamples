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

    std::ifstream file(argv[1], std::ios::binary);
    if (!file) {
        std::cout << "cannot open " << argv[1] << "\n";
        return 1;
    }

    std::vector<unsigned char> bytes(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>());

    std::cout << (isValidPng(bytes) ? "valid PNG" : "not a PNG") << "\n";
    return 0;
}
