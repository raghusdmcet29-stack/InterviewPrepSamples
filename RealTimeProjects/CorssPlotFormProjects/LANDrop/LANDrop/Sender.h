//
//  Sender.h
//  LANDrop
//
//  Created by Anussha on 03/12/26.
//

#ifndef Sender_h
#define Sender_h
#pragma once
#include "platform.h"

class Sender {
public:
    explicit Sender(const std::string& name) : myName(name) {
        sock = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock == INVALID_SOCKET) return;
        
        int yes = 1;
        setsockopt(sock, SOL_SOCKET, SO_BROADCAST,
                           reinterpret_cast<const char*>(&yes), sizeof(yes));
        
        destination.sin_family = AF_INET;
        destination.sin_port = htons(9999);
        destination.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    }
    
    ~Sender() {
        if (sock != INVALID_SOCKET) close_socket(sock);
    }
    
    bool isReady() const { return sock != INVALID_SOCKET; }
    
    // Send one announcement: "LANDrop|<name>"
    bool announce() {
        std::string message = "LANDrop|" + myName;
        auto sent = sendto(sock,
                                   message.c_str(),
                                   static_cast<int>(message.size()),
                                   0,
                                   reinterpret_cast<sockaddr*>(&destination),
                                   sizeof(destination));
        return sent >= 0;
    }
    
private:
    SOCKET sock = INVALID_SOCKET;
    std::string myName;
    sockaddr_in destination{};
};

#endif /* Sender_h */
