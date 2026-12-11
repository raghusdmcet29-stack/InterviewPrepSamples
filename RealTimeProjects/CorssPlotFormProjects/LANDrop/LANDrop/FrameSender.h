//
//  FrameSender.h
//  LANDrop
//
//  Created by Anussha on 11/12/26.
//

#ifndef FrameSender_h
#define FrameSender_h

#pragma once
#include "TcpLink.h"
#include <string>
#include <utility>

class FrameSender {
public:
    explicit FrameSender(std::string ip) : ip_(std::move(ip)) {}
    
    bool connect() {
        return link_.connectTo(ip_.c_str());
    }
    
    bool send(const std::string& path) {
        std::string name = path.substr(path.find_last_of("/\\") + 1);
        return link_.sendFile(path, name);
    }
    
    void close() {
        link_.disconnect();
    }
private:
    std::string ip_;
    TcpLink link_;
};

#endif /* FrameSender_h */
