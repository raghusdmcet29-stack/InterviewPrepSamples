//
//  ClipboardWatcher.h
//  LANDrop
//
//  Created by Anussha on 04/12/26.
//

#ifndef ClipboardWatcher_h
#define ClipboardWatcher_h

#include <chrono>
#include <thread>
#include "platform.h"

class ClipboardWatcher {
public:
    // Returns true and fills 'text' only when the clipboard changed since the last check
    bool changed(std::string& text) {
        std::string now = readClipboardText();
        if (now == last_) return false;
        last_ = now;
        if (now.empty()) return false;   // image, file, or empty clipboard: don't send
        text = now;
        return true;
    }
    
    // Call this when we write text received from the other machine,
        // so we don't send it back again
    void ignore(const std::string& text) {
        last_ = text;
    }
private:
    std::string last_ = readClipboardText();  // ignore what was already there at startup
};

#endif /* ClipboardWatcher_h */
