//
//  main.cpp
//  FolderDiff
//
//  Created by Anussha on 22/12/26.
//

#include <filesystem>
#include <iostream>
#include "Blocks.hpp"
#include "DirectoryEnumerator.h"
#include "FileMatcher.h"
#include "FileCompare.h"
#include "CopyFile.h"

int main(int argc, char* argv[]) {
    
    if (argc < 3) {
        std::cout << "usage: FolderDiff <first folder> <second folder>\n";
        return 1;
    }
    
    std::vector<std::string> firstFiles  = enumerateFiles(argv[1]);
    std::vector<std::string> secondFiles = enumerateFiles(argv[2]);
    
    std::cout << "first folder: "  << firstFiles.size()  << " files\n";
    std::cout << "second folder: " << secondFiles.size() << " files\n";
    
    MatchResult m = matchFiles(firstFiles, secondFiles);
    std::cout << "in both: "     << m.inBoth.size()     << "\n";
    std::cout << "only first: "   << m.onlyFirst.size()  << "\n";
    std::cout << "only second: "  << m.onlySecond.size() << "\n";
    
    fs::path firstRoot(argv[1]);
    fs::path secondRoot(argv[2]);

    std::vector<std::string> changed;
    std::vector<std::string> unreadable;
    for (const auto& rel : m.inBoth) {
        CompareResult r = compareContents(firstRoot / rel, secondRoot / rel);
        if (r == CompareResult::Different) changed.push_back(rel);
        else if (r == CompareResult::Error) unreadable.push_back(rel);
    }

    std::cout << "changed: " << changed.size() << "\n";
    for (const auto& rel : changed) {
        std::cout << "  " << (secondRoot / rel).string() << "\n";
    }
    std::cout << "cannot read: " << unreadable.size() << "\n";
    for (const auto& rel : unreadable) {
        std::cout << "  " << (secondRoot / rel).string() << "\n";
    }
    
    std::cout << "copying only in first to second: " << m.onlyFirst.size() << "\n";
    for (const auto& rel : m.onlyFirst) {
        bool ok = copyWholeFile(firstRoot / rel, secondRoot / rel);
        std::cout << "  " << (ok ? "copied " : "failed ") << (firstRoot / rel).string() << "\n";
    }

    std::cout << "copying only in second to first: " << m.onlySecond.size() << "\n";
    for (const auto& rel : m.onlySecond) {
        bool ok = copyWholeFile(secondRoot / rel, firstRoot / rel);
        std::cout << "  " << (ok ? "copied " : "failed ") << (secondRoot / rel).string() << "\n";
    }
    
    return 0;
}
