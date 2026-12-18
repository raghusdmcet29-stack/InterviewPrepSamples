//
//  png_utils.hpp
//  imagetool
//
//  Created by Anussha on 16/12/26.
//

#ifndef png_utils_hpp
#define png_utils_hpp

#include <iostream>

// Declarations for PNG helper functions. This file says WHAT the functions do.
// The matching png_utils.cpp file says HOW they do it.

#pragma once                      // Include this file only once per build, even if several files include it.
#include <cstddef>                // std::size_t: an unsigned type used for sizes and positions.
#include <cstdint>                // std::uint32_t: an unsigned 32-bit integer, always exactly 4 bytes.
#include <vector>                 // std::vector: the list that holds the file's bytes.
#include <cstdint>

struct MarginSize {
    uint32_t width;
    uint32_t height;
};

inline constexpr std::uint32_t maxSide = 16384;


// Reads 4 bytes starting at position pos and returns them as one number.
// The bytes are big-endian: the first byte is the most significant.
// Example: bytes 00 00 01 2C at pos give 300.
std::uint32_t readBigEndian32(const std::vector<unsigned char>& bytes, std::size_t pos);

// Returns true if the first 8 bytes match the PNG signature.
// Returns false for short files and for anything that isn't a PNG.
bool isValidPng(const std::vector<unsigned char>& bytes);

// readFirstBytes: opens the file at 'path' and returns up to 'count' bytes from its start.
// Returns fewer bytes if the file is shorter than 'count'.
std::vector<unsigned char> readFirstBytes(const char* path, size_t count);

// Reads one chunk's length and name at 'pos'. Returns false if the bytes run out.
bool readChunkHeader(const std::vector<unsigned char>& bytes, std::size_t pos,
                     std::uint32_t& length, std::string& name);

// Walks through every chunk in the file and prints its name and length.
void printAllChunks(const std::vector<unsigned char>& bytes);

// Reads the entire file at 'path' into a byte list. Returns an empty list if it can't be opened.
std::vector<unsigned char> readWholeFile(const char* path);

// Joins the data of every IDAT chunk, in file order, into one byte list.
std::vector<unsigned char> collectIdatData(const std::vector<unsigned char>& bytes);

// The first byte of a zlib stream: low 4 bits are the method, 8 means deflate.
bool isDeflateStream(const std::vector<unsigned char>& stream);

// Decompresses the zlib stream. 'expectedSize' must be large enough for the output.
std::vector<unsigned char> decompressStream(const std::vector<unsigned char>& stream,
                                            std::size_t expectedSize, bool& ok);

// Undoes the Sub filter (type 1) on one row. 'bpp' is bytes per pixel (4 for RGBA).
void unfilterSub(std::vector<unsigned char>& row, std::size_t bpp);

// Undoes the Up filter (type 2). 'prev' is the already-decoded row above.
void unfilterUp(std::vector<unsigned char>& row, const std::vector<unsigned char>& prev);

// Turns each RGB or RGBA pixel into gray. Alpha (the 4th byte) is left alone.
void toGrayscale(std::vector<unsigned char>& image, int channels);

// Returns false if the input is invalid or the result is too big.
bool computeMarginSize(uint32_t width, uint32_t height,
                       uint32_t margin, MarginSize& out);

#endif /* png_utils_hpp */
