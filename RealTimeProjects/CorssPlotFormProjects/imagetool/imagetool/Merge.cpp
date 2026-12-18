//
//  Merge.cpp
//  imagetool
//
//  Created by Anussha on 18/12/26.
//

#include "Merge.hpp"
#include "PngWriter.hpp"
#include <algorithm>

// Returns one pixel as RGB. Gray images are copied into all three channels.
static void getRgb(const Image& img, std::uint32_t x, std::uint32_t y, unsigned char out[3]) {
    std::size_t i = (static_cast<std::size_t>(y) * img.width + x) * img.channels;
    if (img.channels >= 3) {
        out[0] = img.pixels[i];
        out[1] = img.pixels[i + 1];
        out[2] = img.pixels[i + 2];
    } else {
        out[0] = out[1] = out[2] = img.pixels[i];
    }
}

bool mergeRow(const std::vector<Image>& images, const std::string& outPath) {
    if (images.empty()) return false;

    // Total width is the sum of all widths. The height is the tallest image.
    std::uint64_t totalW = 0;
    std::uint32_t maxH = 0;
    for (const Image& img : images) {
        totalW += img.width;
        maxH = std::max(maxH, img.height);
    }
    if (totalW > maxSide) return false;  // stay within the size limit
    std::uint32_t outW = static_cast<std::uint32_t>(totalW);

    // Build the merged image in memory, row by row, as RGB.
    std::vector<unsigned char> rgb;
    rgb.reserve(static_cast<std::size_t>(outW) * maxH * 3);

    for (std::uint32_t y = 0; y < maxH; y++) {
        for (std::uint32_t x = 0; x < outW; x++) {
            unsigned char px[3] = {255, 255, 255};  // white by default

            // Find which image this x position falls in.
            // Subtract the widths of the images before it to get the x inside that image.
            std::uint32_t offset = 0;
            for (const Image& img : images) {
                if (x < offset + img.width) {
                    if (y < img.height) {
                        getRgb(img, x - offset, y, px);
                    }
                    break;
                }
                offset += img.width;
            }
            rgb.insert(rgb.end(), px, px + 3);
        }
    }

    return writePng(outPath, outW, maxH, rgb);
}
