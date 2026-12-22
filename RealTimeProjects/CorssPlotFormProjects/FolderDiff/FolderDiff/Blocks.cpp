//
//  Blocks.cpp
//  FolderDiff
//
//  Created by Anussha on 22/12/26.
//

#include "Blocks.hpp"
#include <fstream>

unsigned long long fingerprint(const char* data, int size) {
    unsigned long long total = 0;
    for (int i = 0; i < size; i++) {
        // Turn each byte into a number from 0 to 255 and add it to the total.
        total += static_cast<unsigned char>(data[i]);
    }
    return total;
}

bool sameBytes(const char* a, const char* b, int size) {
    for (int i = 0; i < size; i++) {
        // If one byte differs, the blocks are different, so stop here.
        if (a[i] != b[i]) {
            return false;
        }
    }
    // Every byte matched.
    return true;
}

bool sameContents(const std::string& oldPath, const std::string& newPath) {
    std::ifstream oldFile(oldPath, std::ios::binary);
    std::ifstream newFile(newPath, std::ios::binary);
    
    char oldBuf[kBlockSize];
    char newBuf[kBlockSize];
    
    while (true) {
        oldFile.read(oldBuf, kBlockSize);
        std::streamsize oldGot = oldFile.gcount();
        newFile.read(newBuf, kBlockSize);
        std::streamsize newGot = newFile.gcount();
        
        // Both files ended at the same place.
        if (oldGot == 0 && newGot == 0) {
            return true;
        }
        
        // Different block sizes or different bytes means the files differ.
        if (oldGot != newGot) {
            return false;
        }
        
        if (!sameBytes(oldBuf, newBuf, static_cast<int>(oldGot))) {
            return false;
        }
    }
    
    return true;
}
