//
//  main.cpp
//  imagetool
//
//  Created by Anussha on 16/12/26.
//

#include <cstdint>
#include <cstdio>
#include <iostream>
#include <vector>

#include "png_utils.hpp"

// Step 1: check that the file is a PNG.
static bool checkPng(const std::vector<unsigned char>& bytes) {
    if (bytes.size() < 24) {
        std::cout << "invalid PNG: file is too short or cannot be read\n";
        return false;
    }
    if (!isValidPng(bytes)) {
        std::cout << "not a PNG\n";
        return false;
    }
    return true;
}

// Step 2: read the width and height from the IHDR chunk, and check them.
static bool readSize(const std::vector<unsigned char>& bytes,
                     std::uint32_t& width, std::uint32_t& height) {
    width  = readBigEndian32(bytes, 16);  // bytes 16-19
    height = readBigEndian32(bytes, 20);  // bytes 20-23

    if (width == 0 || height == 0) {
        std::cout << "invalid PNG: width or height is zero\n";
        return false;
    }
    if (width > maxSide || height > maxSide) {
        std::cout << "invalid PNG: width or height is larger than " << maxSide << "\n";
        return false;
    }

    std::cout << "valid PNG, size: " << width << " x " << height << "\n";
    return true;
}

// Step 3: read and print every chunk header.
static void listChunks(const std::vector<unsigned char>& bytes) {
    std::cout << "chunks:\n";
    printAllChunks(bytes);
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "usage: imagetool <file.png> [output.ppm]\n";
        return 1;
    }

    auto bytes = readWholeFile(argv[1]);

    // Step 1: is it a PNG?
    if (!checkPng(bytes)) {
        return 1;
    }

    // Step 2: width and height.
    std::uint32_t width = 0, height = 0;
    if (!readSize(bytes, width, height)) {
        return 1;
    }
    
    // Step 2b (temporary): check the margin size with a 10-pixel margin.
        MarginSize marginSize{};
        if (!computeMarginSize(width, height, 10, marginSize)) {
            std::cout << "margin: size too large\n";
            return 1;
        }
        std::cout << "with 10-pixel margin: " << marginSize.width
                  << " x " << marginSize.height << "\n";


    // Step 3: chunk headers.
    listChunks(bytes);

    // Step 4: decode the picture data.
    auto idat = collectIdatData(bytes);
    std::cout << "IDAT data total: " << idat.size() << " bytes\n";

    if (!isDeflateStream(idat)) {
        std::cout << "not a deflate stream\n";
        return 1;
    }
    if (bytes[24] != 8) {
        std::cout << "only 8-bit PNGs are supported for now\n";
        return 1;
    }

    int channels = 0;  // bytes per pixel
    switch (bytes[25]) {
        case 0: channels = 1; break;  // gray
        case 2: channels = 3; break;  // RGB
        case 4: channels = 2; break;  // gray + alpha
        case 6: channels = 4; break;  // RGBA
        default: break;
    }
    if (channels == 0) {
        std::cout << "unsupported color type\n";
        return 1;
    }

    std::size_t rowBytes = 1 + static_cast<std::size_t>(width) * channels;
    std::size_t expected = static_cast<std::size_t>(height) * rowBytes;

    bool ok = false;
    auto pixels = decompressStream(idat, expected, ok);
    if (!ok || pixels.size() != expected) {
        std::cout << "decompress failed\n";
        return 1;
    }
    std::cout << "decompressed bytes: " << pixels.size() << " (expected " << expected << ")\n";

    // Step 5: undo the filters, row by row.
    std::size_t dataBytes = rowBytes - 1;
    std::vector<unsigned char> image;
    image.reserve(static_cast<std::size_t>(height) * dataBytes);

    std::vector<unsigned char> prevRow(dataBytes, 0);
    int counts[5] = {0, 0, 0, 0, 0};

    for (std::uint32_t r = 0; r < height; r++) {
        std::size_t start = static_cast<std::size_t>(r) * rowBytes;
        int type = pixels[start];

        if (type > 4) {
            std::cout << "bad filter type " << type << " at row " << r << "\n";
            return 1;
        }
        if (type == 3 || type == 4) {
            std::cout << "filter " << type << " not supported yet, row " << r << "\n";
            return 1;
        }
        counts[type]++;

        std::vector<unsigned char> row(pixels.begin() + start + 1,
                                       pixels.begin() + start + rowBytes);

        if (type == 1) {
            unfilterSub(row, channels);
        } else if (type == 2) {
            unfilterUp(row, prevRow);
        }

        image.insert(image.end(), row.begin(), row.end());
        prevRow = row;
    }

    std::cout << "filter counts: none " << counts[0] << ", sub " << counts[1]
              << ", up " << counts[2] << "\n";

    // Step 6: grayscale.
    toGrayscale(image, channels);

    // Step 7: save the result. Output path is optional; default is gray.ppm.
    const char* outPath = (argc >= 3) ? argv[2] : "gray.ppm";
    std::FILE* out = std::fopen(outPath, "wb");
    if (!out) {
        std::cout << "cannot write " << outPath << "\n";
        return 1;
    }
    std::fprintf(out, "P6\n%u %u\n255\n", width, height);
    for (std::size_t i = 0; i < image.size(); i += channels) {
        std::fwrite(&image[i], 1, 3, out);  // R, G, B only
    }
    std::fclose(out);
    std::cout << "saved " << outPath << "\n";

    return 0;
}
