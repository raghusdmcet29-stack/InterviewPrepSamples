//
//  main.cpp
//  FolderDiff
//
//  Created by Anussha on 22/12/26.
//

#include <iostream>
#include <fstream>
#include "Blocks.hpp"


int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "usage: FolderDiff <old file> <new file>\n";
        return 1;
    }

    std::ifstream oldFile(argv[1], std::ios::binary);
    if (!oldFile) {
        std::cout << "cannot read " << argv[1] << "\n";
        return 1;
    }
    
    std::ifstream newFile(argv[2], std::ios::binary);
    if (!newFile) {
        std::cout << "cannot read " << argv[2] << "\n";
        return 1;
    }
    
    std::cout << "both files opened\n";
    
    char oldBuf[kBlockSize];
    char newBuf[kBlockSize];
    int block = 0;
    
    while (true) {
        // Read the next block from each file.
        oldFile.read(oldBuf, kBlockSize);
        std::streamsize oldGot = oldFile.gcount();
        newFile.read(newBuf, kBlockSize);
        std::streamsize newGot = newFile.gcount();
        
        // Both files ended, so we're done.
        if (oldGot == 0 && newGot == 0) {
            break;
        }
        
        block++;
        
        bool changed = true;

        // Only blocks that read the same number of bytes can match.
        if (oldGot == newGot && oldGot > 0) {
            int size = static_cast<int>(oldGot);

            // Different fingerprints: the block changed, so changed stays true.
            // Matching fingerprints: confirm with a byte-by-byte check.
            if (fingerprint(oldBuf, size) == fingerprint(newBuf, size)) {
                changed = !sameBytes(oldBuf, newBuf, size);
            }
        }

        if (changed) {
            std::cout << "block " << block << " changed\n";
        }
    }
    std::cout << "compared " << block << " blocks\n";
    
    return 0;
}
