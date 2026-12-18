//
//  Blocks.hpp
//  FolderDiff
//
//  Created by Anussha on 18/12/26.
//

// Include guard: if this file is included twice in the same build,
// the code between #ifndef and #endif is skipped the second time.
#ifndef Blocks_hpp
#define Blocks_hpp

#include <cstddef>  // std::size_t: an unsigned integer type for sizes and counts
#include <string>   // std::string: text type used for the file path

// constexpr: the value is fixed at compile time and cannot change.
// 4096 bytes = 4 KB. This is the size of each block.
constexpr std::size_t kBlockSize = 4096;

// Declares the function. The definition lives in Blocks.cpp.
//   path:  the file to check
//   count: receives the number of blocks (passed by reference, so the
//          function can write to the caller's variable)
//   return: true if the file was read, false if it could not be read
bool countBlocks(const std::string& path, std::size_t& count);

#endif /* Blocks_hpp */
