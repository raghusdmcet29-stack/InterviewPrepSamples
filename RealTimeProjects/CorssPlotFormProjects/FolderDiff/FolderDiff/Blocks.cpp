//
//  Blocks.cpp
//  FolderDiff
//
//  Created by Anussha on 18/12/26.
//

#include <cstddef>   // std::size_t
#include <iostream>  // std::cout: prints text to the console
#include "Blocks.hpp"

int main(int argc, char* argv[]) {
    // argc is the number of command-line arguments, including the program name.
    // argv[1] is the file path passed in through Xcode's scheme arguments.
    if (argc < 2) {
        std::cout << "usage: FolderDiff <file>\n";
        return 1;  // a non-zero return means the program failed
    }

    // count is set by countBlocks() if it succeeds.
    std::size_t count = 0;
    if (!countBlocks(argv[1], count)) {
        std::cout << "cannot read " << argv[1] << "\n";
        return 1;
    }

    std::cout << "blocks of " << kBlockSize << " bytes: " << count << "\n";
    return 0;  // zero means success
}
