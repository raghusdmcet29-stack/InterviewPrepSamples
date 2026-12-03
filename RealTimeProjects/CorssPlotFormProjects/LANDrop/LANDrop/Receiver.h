//
//  Receiver.h
//  LANDrop
//
//  Created by Anussha on 03/12/26.
//

#ifndef Receiver_h
#define Receiver_h
#pragma once
#include "platform.h"
#include <map>

enum class Event { Message, Timeout, Error };

class Receiver {
public:
    explicit Receiver(const std::string& name) : myName(name) {
        sock = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock == INVALID_SOCKET) return;
        
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(9999);
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        
        if (bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
            close_socket(sock);
            sock = INVALID_SOCKET;
            return;
        }
    
#ifdef _WIN32
    DWORD ms = 2000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
                       reinterpret_cast<const char*>(&ms), sizeof(ms));
#else
    timeval tv{};
    tv.tv_sec = 2;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
}
    ~Receiver() {
        if (sock != INVALID_SOCKET) close_socket(sock);
    }
    
    bool isReady() const { return sock != INVALID_SOCKET; }
    
    // Wait for one message, or until the 2-second timeout passes
    Event waitOnce() {
        char buffer[1024];
        sockaddr_in from{};
        socklen_t fromLen = sizeof(from);
        
        auto got = recvfrom(sock, buffer, sizeof(buffer), 0,
                                    reinterpret_cast<sockaddr*>(&from), &fromLen);
        if (got < 0) {
            return wasTimeout() ? Event::Timeout : Event::Error;
        }
        
        std::string text(buffer, got);
        // Ignore anything that isn't a LANDrop announcement
        if (text.rfind("LANDrop|", 0) != 0) {
            return Event::Message;
        }
        
        std::string name = text.substr(8);
        
        // Ignore our own announcements
        if (name == myName) {
            return Event::Message;
        }
        
        char ipText[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &from.sin_addr, ipText, sizeof(ipText));
        std::string address = ipText;
        
        // Print only when the device is new, or when its name has changed
        auto found = devices.find(address);
        if (found == devices.end() || found->second != name) {
            devices[address] = name;
            std::cout << "Found device: " << name << " at " << address << "\n";
        }

        return Event::Message;
    }
    
private:
    SOCKET sock = INVALID_SOCKET;
    std::string myName;
    std::map<std::string, std::string> devices;  // address -> name
};

#endif /* Receiver_h */
