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

enum class CompareResult { Same, Different, Error };

// Returns true if both files have identical contents.
CompareResult compareContents(const fs::path& a, const fs::path& b) {
    std::ifstream fa(a, std::ios::binary);
    std::ifstream fb(b, std::ios::binary);
    if (!fa || !fb) return CompareResult::Error;
    
    std::error_code ecA, ecB;
    auto sizeA = fs::file_size(a, ecA);
    auto sizeB = fs::file_size(b, ecB);
    if (ecA || ecB) return CompareResult::Error;
    if (sizeA != sizeB) return CompareResult::Different;
    
    const std::size_t kBlockSize = 4096;
    std::vector<char> bufA(kBlockSize), bufB(kBlockSize);
    
    while (fa && fb) {
        fa.read(bufA.data(), kBlockSize);
        fb.read(bufB.data(), kBlockSize);
        std::streamsize na = fa.gcount();
        std::streamsize nb = fb.gcount();
        
        if (na != nb) return CompareResult::Different;
        if (na == 0) break;
        if (!std::equal(bufA.begin(), bufA.begin() + na, bufB.begin())) return CompareResult::Different;
    }
    return CompareResult::Same;;
}

#endif /* FileCompare_h */
