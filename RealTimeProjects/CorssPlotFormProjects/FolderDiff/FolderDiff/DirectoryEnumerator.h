//
//  DirectoryEnumerator.h
//  FolderDiff
//
//  Created by Anussha on 23/12/26.
//

#ifndef DirectoryEnumerator_h
#define DirectoryEnumerator_h

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// Returns the path of every regular file under 'folder',
// relative to 'folder', using '/' as the separator.
inline std::vector<std::string> enumerateFiles(const fs::path& folder) {
    std::vector<std::string> files;
    
    for (const auto& entry : fs::recursive_directory_iterator(folder)) {
        if (entry.is_regular_file()) {
            files.push_back(fs::relative(entry.path(), folder).generic_string());
        }
    }
    return files;
}

#endif /* DirectoryEnumerator_h */
