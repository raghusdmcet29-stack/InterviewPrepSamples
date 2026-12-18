//
//  png_utils.hpp
//  imagetool
//
//  Created by Anussha on 16/12/26.
//

#ifndef png_utils_hpp
#define png_utils_hpp

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Largest width or height we accept for any PNG.
constexpr std::uint32_t maxSide = 16384;

// ---- reading PNG files ----
bool isValidPng(const std::vector<unsigned char>& bytes);
std::uint32_t readBigEndian32(const std::vector<unsigned char>& bytes, std::size_t pos);
bool readChunkHeader(const std::vector<unsigned char>& bytes, std::size_t pos,
                     std::uint32_t& length, std::string& name);
void printAllChunks(const std::vector<unsigned char>& bytes);
std::vector<unsigned char> readWholeFile(const char* path);
std::vector<unsigned char> collectIdatData(const std::vector<unsigned char>& bytes);
bool isDeflateStream(const std::vector<unsigned char>& stream);
std::vector<unsigned char> decompressStream(const std::vector<unsigned char>& stream,
                                            std::size_t expectedSize, bool& ok);

// ---- undoing PNG filters and color conversion ----
void unfilterSub(std::vector<unsigned char>& row, std::size_t bpp);
void unfilterUp(std::vector<unsigned char>& row, const std::vector<unsigned char>& prevRow);
void toGrayscale(std::vector<unsigned char>& image, int channels);

// ---- decoded image, used by merge ----
struct Image {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    int channels = 0;                   // bytes per pixel: 1 gray, 2 gray+alpha, 3 RGB, 4 RGBA
    std::vector<unsigned char> pixels;  // unfiltered pixel data, row by row
};

// Reads and decodes a PNG file. Returns false if it is not a readable 8-bit PNG.
bool decodePng(const std::string& path, Image& img);

// Size of two images placed side by side: width added, height is the taller one.
bool computeHorizontalSize(std::uint32_t w1, std::uint32_t h1,
                           std::uint32_t w2, std::uint32_t h2,
                           std::uint32_t& outW, std::uint32_t& outH);
// Filter type 3 ("Average"). Undoes the average-of-neighbors filter for one row.
//   row     : the stored bytes of this row. Restored in place.
//   prevRow : the already restored row above this one.
//   bpp     : bytes per pixel (1 for gray, 3 for RGB, 4 for RGBA).
void unfilterAverage(std::vector<unsigned char>& row,
                     const std::vector<unsigned char>& prevRow,
                     std::size_t bpp);

// Filter type 4 ("Paeth"). Undoes the Paeth predictor filter for one row.
//   row     : the stored bytes of this row. Restored in place.
//   prevRow : the already restored row above this one.
//   bpp     : bytes per pixel (1 for gray, 3 for RGB, 4 for RGBA).
void unfilterPaeth(std::vector<unsigned char>& row,
                   const std::vector<unsigned char>& prevRow,
                   std::size_t bpp);

#endif /* png_utils_hpp */
