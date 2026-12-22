//
//  Blocks.cpp
//  FolderDiff
//
//  Created by Anussha on 22/12/26.
//

#include "Blocks.hpp"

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
