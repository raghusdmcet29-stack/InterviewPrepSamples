//
//  FileMatcher.h
//  FolderDiff
//
//  Created by Anussha on 23/12/26.
//

#ifndef FileMatcher_h
#define FileMatcher_h

#include <set>
#include <string>
#include <vector>

struct MatchResult {
    std::vector<std::string> inBoth;     // in both folders, may still differ in contents
    std::vector<std::string> onlyFirst;  // only in the first folder
    std::vector<std::string> onlySecond; // only in the second folder
};

    inline MatchResult matchFiles(const std::vector<std::string>& first,
                                  const std::vector<std::string>& second) {
        
        std::set<std::string> firstSet(first.begin(), first.end());
        std::set<std::string> secondSet(second.begin(), second.end());
        
        MatchResult result;
        
        for (const auto& path : first) {
            if (secondSet.count(path)) {
                result.inBoth.push_back(path);
            }else {
                result.onlyFirst.push_back(path);
            }
        }
        
        for (const auto& path : second) {
            if (!firstSet.count(path)) {
                result.onlySecond.push_back(path);
            }
        }
        return result;
    }


#endif /* FileMatcher_h */
