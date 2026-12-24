//
//  CopyFile.h
//  FolderDiff
//
//  Created by Anussha on 24/12/26.
//

#ifndef CopyFile_h
#define CopyFile_h

#include <filesystem>
namespace fs = std::filesystem;

// Copies one file, creating any missing parent folders first.
inline bool copyWholeFile(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    if (ec) return false;
    fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec);
    return !ec;
}

#endif /* CopyFile_h */
