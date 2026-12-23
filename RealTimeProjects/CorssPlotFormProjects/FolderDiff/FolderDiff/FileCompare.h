//
//  FileCompare.h
//  FolderDiff
//
//  Created by Anussha on 23/12/26.
//

#ifndef FileCompare_h
#define FileCompare_h

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

// Returns true if both files have identical contents.
inline bool sameContents(const fs::path& a, const fs::path& b) {
    std::error_code ecA, ecB;
    auto sizeA = fs::file_size(a, ecA);
    auto sizeB = fs::file_size(b, ecB);
    if (ecA || ecB) return false;
    if (sizeA != sizeB) return false;
    
    std::ifstream fa(a, std::ios::binary);
    std::ifstream fb(b, std::ios::binary);
    if (!fa || !fb) return false;
    
    const std::size_t kBlockSize = 4096;
    std::vector<char> bufA(kBlockSize), bufB(kBlockSize);
    
    while (fa && fb) {
        fa.read(bufA.data(), kBlockSize);
        fb.read(bufB.data(), kBlockSize);
        std::streamsize na = fa.gcount();
        std::streamsize nb = fb.gcount();
        
        if (na != nb) return false;
        if (na == 0) break;
        if (!std::equal(bufA.begin(), bufA.begin() + na, bufB.begin())) return false;
    }
    return true;
}

#endif /* FileCompare_h */
