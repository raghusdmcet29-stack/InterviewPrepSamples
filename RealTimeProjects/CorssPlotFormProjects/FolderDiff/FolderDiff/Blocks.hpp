//
//  Blocks.hpp
//  FolderDiff
//
//  Created by Anussha on 22/12/26.
//

#ifndef BLOCKS_HPP
#define BLOCKS_HPP
#include <string>

// Each file is split into pieces of this many bytes.
const int kBlockSize = 4096;

// Gives a number for a block by adding up its byte values.
unsigned long long fingerprint(const char* data, int size);

// Checks whether two blocks have exactly the same bytes.
bool sameBytes(const char* a, const char* b, int size);

// Checks whether two files have exactly the same contents.
bool sameContents(const std::string& oldPath, const std::string& newPath);

#endif
