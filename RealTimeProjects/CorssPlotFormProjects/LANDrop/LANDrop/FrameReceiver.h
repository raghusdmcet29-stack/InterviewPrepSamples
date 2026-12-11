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
        return link_.receiveFile(saveDir_, name);
    }
    
    void close() {
        link_.disconnect();
    }
    
private:
    std::string saveDir_;
    TcpLink link_;
};

#endif /* FrameReceiver_h */
