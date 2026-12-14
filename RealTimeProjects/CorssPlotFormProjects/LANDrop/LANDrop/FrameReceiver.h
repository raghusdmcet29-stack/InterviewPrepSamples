//
//  FrameReceiver.h
//  LANDrop
//
//  Created by Anussha on 11/12/26.
//

#ifndef FrameReceiver_h
#define FrameReceiver_h
#pragma once
#include "TcpLink.h"
#include <mutex>
#include <string>
#include <utility>

class FrameReceiver {
public:
    explicit FrameReceiver(std::string saveDir) : saveDir_(std::move(saveDir)) {}
    
    bool waitForSender() {
        return link_.listenAndAccept();
    }
    
    // Receives one frame. On success, name holds the saved file name.
    bool receive(std::string& name) {
        if (!link_.receiveFile(saveDir_, name)) {
            return false;
        }
        // Put the full path of the newest frame in the mailbox.
        std::lock_guard<std::mutex> lock(mailboxMutex_);
        latestFrame_ = saveDir_ + "/" + name;
        hasLatest_ = true;
        return true;
    }
    
    // Copies the newest frame path into 'path'. Returns false if no frame has arrived yet.
    bool getLatest(std::string& path) {
        std::lock_guard<std::mutex> lock(mailboxMutex_);
        if (!hasLatest_) {
            return false;
        }
        path = latestFrame_;
        return true;
    }
    
    void close() {
        link_.disconnect();
    }
    
private:
    std::string saveDir_;
    TcpLink link_;
    
    std::mutex mailboxMutex_;
    std::string latestFrame_;
    bool hasLatest_ = false;
};

#endif /* FrameReceiver_h */
