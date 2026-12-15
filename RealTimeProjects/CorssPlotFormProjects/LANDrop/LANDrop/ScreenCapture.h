//
//  ScreenCapture.h
//  LANDrop
//
//  Created by Anussha on 11/12/26.
//

#ifndef ScreenCapture_h
#define ScreenCapture_h

#pragma once
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <string>
#include <utility>
#include <iostream>
#ifdef _WIN32
#include "WinCapture.h"
#endif

class ScreenCapture {
public:
    explicit ScreenCapture(std::string folder) : folder_(std::move(folder)) {}
    
    // Takes one screenshot. On success, outPath holds the saved file's path.
    bool capture(std::string& outPath) {
#ifdef __APPLE__
        auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch()).count();
        outPath = folder_ + "/frame_" + std::to_string(now) + ".png";
        std::string cmd = "screencapture -x \"" + outPath + "\"";
        if (std::system(cmd.c_str()) != 0) return false;
        std::ifstream check(outPath);
        return check.good();
#elif defined(_WIN32)
        outPath = WinCapture::captureToFolder(folder_);
        return !outPath.empty();
#else
        std::cout << "Screen capture is only supported on macOS and Windows\n";
        return false;
#endif
    }
private:
    std::string folder_;
};

#endif /* ScreenCapture_h */
