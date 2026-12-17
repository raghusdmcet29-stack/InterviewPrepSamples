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

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cout << "usage: imagetool <file.png>\n";
        return 1;
    }

    // 1. Read the whole file.
    auto bytes = readWholeFile(argv[1]);

    // 2. Check the header: 24 bytes are needed for signature, size and checks.
    if (bytes.size() < 24) {
        std::cout << "invalid PNG: file is too short or cannot be read\n";
        return 1;
    }
    if (!isValidPng(bytes)) {
        std::cout << "not a PNG\n";
        return 1;
    }

    std::uint32_t width  = readBigEndian32(bytes, 16);  // bytes 16-19
    std::uint32_t height = readBigEndian32(bytes, 20);  // bytes 20-23

    if (width == 0 || height == 0) {
        std::cout << "invalid PNG: width or height is zero\n";
        return 1;
    }
    if (width > maxSide || height > maxSide) {
        std::cout << "invalid PNG: width or height is larger than " << maxSide << "\n";
        return 1;
    }
    std::cout << "valid PNG, size: " << width << " x " << height << "\n";

    // 3. List the chunks (for information only).
    printAllChunks(bytes);

    // 4. Join the compressed picture data from all IDAT chunks.
    auto idat = collectIdatData(bytes);
    std::cout << "IDAT data total: " << idat.size() << " bytes\n";

    if (!isDeflateStream(idat)) {
        std::cout << "not a deflate stream\n";
        return 1;
    }

    // 5. Bit depth is byte 24, color type is byte 25.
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

    // 6. Decompress. Each row is 1 filter byte + width * channels bytes.
    std::size_t rowBytes = 1 + static_cast<std::size_t>(width) * channels;
    std::size_t expected = static_cast<std::size_t>(height) * rowBytes;

    bool ok = false;
    auto pixels = decompressStream(idat, expected, ok);
    if (!ok || pixels.size() != expected) {
        std::cout << "decompress failed\n";
        return 1;
    }
    std::cout << "decompressed bytes: " << pixels.size() << " (expected " << expected << ")\n";

    // 7. Undo the filters, row by row. 'image' collects the real pixel bytes.
    std::size_t dataBytes = rowBytes - 1;  // bytes per row without the filter byte
    std::vector<unsigned char> image;
    image.reserve(static_cast<std::size_t>(height) * dataBytes);

    std::vector<unsigned char> prevRow(dataBytes, 0);  // the row above row 0 is all zeros
    int counts[5] = {0, 0, 0, 0, 0};

    for (std::uint32_t r = 0; r < height; r++) {
        std::size_t start = static_cast<std::size_t>(r) * rowBytes;
        int type = pixels[start];  // the filter byte for this row

        if (type > 4) {
            std::cout << "bad filter type " << type << " at row " << r << "\n";
            return 1;
        }
        if (type == 3 || type == 4) {
            std::cout << "filter " << type << " not supported yet, row " << r << "\n";
            return 1;
        }
        counts[type]++;

        // Copy this row's data, without its filter byte.
        std::vector<unsigned char> row(pixels.begin() + start + 1,
                                       pixels.begin() + start + rowBytes);

        if (type == 1) {
            unfilterSub(row, channels);
        } else if (type == 2) {
            unfilterUp(row, prevRow);
        }
        // type 0 (None): the row is already correct.

        image.insert(image.end(), row.begin(), row.end());
        prevRow = row;
    }

    std::cout << "filter counts: none " << counts[0] << ", sub " << counts[1]
              << ", up " << counts[2] << "\n";

    // 8. Show the picture as ASCII art, about 40 columns wide.
    const char* shades = " .:-=+*#%@";  // dark to light
    std::uint32_t stepX = width / 40;
    std::uint32_t stepY = height / 15;
    if (stepX == 0) stepX = 1;
    if (stepY == 0) stepY = 1;

    for (std::uint32_t y = 0; y < height; y += stepY) {
        for (std::uint32_t x = 0; x < width; x += stepX) {
            std::size_t i = (static_cast<std::size_t>(y) * width + x) * channels;

            // Brightness: average of R, G, B (or the single gray value).
            int brightness = (channels >= 3)
                ? (image[i] + image[i + 1] + image[i + 2]) / 3
                : image[i];

            int level = brightness * 9 / 255;  // 0 to 9
            std::cout << shades[level];
        }
        std::cout << "\n";
    }
    
    // Turn the picture gray before saving it.
    toGrayscale(image, channels);
    
    // Save the decoded picture as a PPM image (RGB only; the alpha byte is dropped).
    std::FILE* out = std::fopen("/Users/anussha/Desktop/decoded.ppm", "wb");
    if (out) {
        std::fprintf(out, "P6\n%u %u\n255\n", width, height);
        for (std::size_t i = 0; i + 3 < image.size() + 1; i += channels) {
            std::fwrite(&image[i], 1, 3, out);  // R, G, B of this pixel
        }
        std::fclose(out);
        std::cout << "saved decoded.ppm to Desktop\n";
    }

    return 0;
}
