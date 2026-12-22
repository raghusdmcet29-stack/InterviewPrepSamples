//
//  main.cpp
//  FolderDiff
//
//  Created by Anussha on 22/12/26.
//

#include <filesystem>
#include <iostream>
#include "Blocks.hpp"

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "usage: FolderDiff <old folder> <new folder>\n";
        return 1;
    }

    // Pass 1: files in the old folder.
    for (const auto& entry : std::filesystem::directory_iterator(argv[1])) {
        if (!entry.is_regular_file()) {
            continue;
        }

        std::string name = entry.path().filename().string();
        std::filesystem::path other = std::filesystem::path(argv[2]) / entry.path().filename();

        if (std::filesystem::exists(other)) {
            // Different sizes: changed, no need to read the contents.
            if (std::filesystem::file_size(entry.path()) != std::filesystem::file_size(other)) {
                std::cout << "changed: " << name << "\n";
            } else if (sameContents(entry.path().string(), other.string())) {
                // Same size and same bytes.
                std::cout << "same: " << name << "\n";
            } else {
                // Same size but different bytes.
                std::cout << "changed: " << name << "\n";
            }
        } else {
            std::cout << "removed: " << name << "\n";
        }
    }

    // Pass 2: files in the new folder that are missing from the old folder.
    for (const auto& entry : std::filesystem::directory_iterator(argv[2])) {
        if (!entry.is_regular_file()) {
            continue;
        }

        std::string name = entry.path().filename().string();
        std::filesystem::path other = std::filesystem::path(argv[1]) / entry.path().filename();

        if (!std::filesystem::exists(other)) {
            std::cout << "added: " << name << "\n";
        }
    }
    return 0;
}
