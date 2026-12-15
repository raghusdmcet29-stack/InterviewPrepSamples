//
//  DisplayWindowMac.hpp
//  LANDrop
//
//  Created by Anussha on 15/12/26.
//

#ifndef DisplayWindowMac_h
#define DisplayWindowMac_h
#pragma once
#include <string>

// Mac version of DisplayWindow. Same three functions as the Windows class.
// The AppKit code lives in DisplayWindowMac.mm.
class DisplayWindow {
public:
    DisplayWindow();
    ~DisplayWindow();
    bool create(const char* title, int width, int height);
    bool showFrame(const std::string& path);
    bool pump();
private:
    struct Impl;
    Impl* impl_ = nullptr;
};

#endif /* DisplayWindowMac_h */
