//
//  TcpLink.h
//  LANDrop
//
//  Created by Anussha on 04/12/26.
//

#ifndef TcpLink_h
#define TcpLink_h

#include "platform.h"
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdio>

class TcpLink {
public:
    static const int PORT = 9998;

    // Mac side: wait for one connection
    bool listenAndAccept() {
        listener_ = socket(AF_INET, SOCK_STREAM, 0);
        if (listener_ == INVALID_SOCKET) return false;

        int yes = 1;
        setsockopt(listener_, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port = htons(PORT);

        if (bind(listener_, (sockaddr*)&addr, sizeof(addr)) != 0) return false;
        if (listen(listener_, 1) != 0) return false;
        conn_ = accept(listener_, nullptr, nullptr);
        return conn_ != INVALID_SOCKET;
    }

    // Windows side: connect to the other machine
    bool connectTo(const std::string& ip) {
        conn_ = socket(AF_INET, SOCK_STREAM, 0);
        if (conn_ == INVALID_SOCKET) return false;

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(PORT);
        inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);

        return connect(conn_, (sockaddr*)&addr, sizeof(addr)) == 0;
    }
    // Each message is sent as a 4-byte length, then the bytes
    bool sendText(const std::string& text) {
        uint32_t lenNet = htonl((uint32_t)text.size());
        return sendAll(&lenNet, sizeof(lenNet)) && sendAll(text.data(), text.size());
    }
    
    // Sends a header line as raw bytes (no length prefix)
    bool sendHeader(const std::string& header) {
        return sendAll(header.data(), header.size());
    }
    
    // Sends one file: header line first, then the exact file bytes
    bool sendFile(const std::string& path, const std::string& name) {
        std::ifstream in(path, std::ios::binary | std::ios::ate);
        if (!in) return false;
        
        long long size = (long long)in.tellg();
        in.seekg(0);
        
        if (!sendHeader(Sender::makeFileHeader(name, size))) return false;
        // chunk wise transfer
        const size_t CHUNK = 64 * 1024;
        std::vector<char> buffer(CHUNK);
        long long remaining = size;
        long long sentTotal = 0;
        while (remaining > 0) {
            size_t want = (size_t)std::min<long long>(remaining, (long long)CHUNK);
            if (!in.read(buffer.data(), (std::streamsize)want)) return false;
            if (!sendAll(buffer.data(), want)) return false;
            remaining -= (long long)want;
            sentTotal += (long long)want;
        }
        return true;
    }
    // Keeps sending until every byte has gone out
    bool sendAll(const void* data, size_t size) {
        const char* p = static_cast<const char*>(data);
        size_t sent = 0;
        while (sent < size) {
            auto n = send(conn_, p + sent, (int)(size - sent), 0);
            if (n <= 0) return false;
            sent += (size_t)n;
        }
        return true;
    }
    // Reads one complete message. Returns "" when the connection closes.
    std::string receiveText() {
        uint32_t lenNet = 0;
        if (!recvAll(&lenNet, sizeof(lenNet))) return std::string();
        
        uint32_t len = ntohl(lenNet);
        std::string text(len, '\0');
        if (len > 0 && !recvAll(&text[0], len)) return std::string();
        return text;
    }
    
    
    // Receives one file: reads the header, then exactly 'size' bytes, and saves them in saveDir
    bool receiveFile(const std::string& saveDir, std::string& receivedName) {
        std::string header;
        char c;
        while (recvAll(&c, 1) && c != '\n') {
            header += c;
        }
        // Header format: "FILE <name> <size>". The name may contain spaces,
        // so the size is taken from the end of the line
        
        const std::string prefix = "FILE ";
        if (header.compare(0, prefix.size(), prefix) != 0) return false;
        
        size_t lastSpace = header.rfind(' ');
        if (lastSpace == std::string::npos || lastSpace <= prefix.size()) return false;
        
        receivedName = header.substr(prefix.size(), lastSpace - prefix.size());
        long long size = 0;
        try {
            size = std::stoll(header.substr(lastSpace + 1));
        }catch (...) {
            return false;
        }
        if (receivedName.empty() || size < 0) return false;
        
        std::string finalPath = saveDir + "/" + receivedName;
        std::string partPath = finalPath + ".part";
        
        std::ofstream out(partPath, std::ios::binary);
        if (!out) return false;
        
        // chunk wise write
        const size_t CHUNK = 64 * 1024;
        std::vector<char> buffer(CHUNK);
        long long remaining = size;
        
        while (remaining > 0) {
            size_t want = (size_t)std::min<long long>(remaining, (long long)CHUNK);
            if (!recvAll(buffer.data(), want)) {
                out.close();
                std::remove(partPath.c_str());
                return false;
            }
            out.write(buffer.data(), (std::streamsize)want);
            if (!out.good()){
                out.close();
                std::remove(partPath.c_str());
                return false;
            }
            remaining -= (long long)want;
        }
        out.close();
        if (std::rename(partPath.c_str(), finalPath.c_str()) != 0) {
            std::remove(partPath.c_str());
            return false;
        }
        return true;
    }
    
    // Keeps reading until exactly 'size' bytes have arrived
    bool recvAll(void* data, size_t size) {
        char* p = static_cast<char*>(data);
        size_t got = 0;
        while (got < size) {
            auto n = recv(conn_, p + got, (int)(size - got), 0);
            if (n <= 0) {
                return false;
            }
            got += (size_t)n;
        }
        return true;
    }

    void disconnect() {
        if (conn_ != INVALID_SOCKET) close_socket(conn_);
        if (listener_ != INVALID_SOCKET) close_socket(listener_);
        conn_ = INVALID_SOCKET;
        listener_ = INVALID_SOCKET;
    }

private:
    SOCKET listener_ = INVALID_SOCKET;
    SOCKET conn_ = INVALID_SOCKET;
};

#endif /* TcpLink_h */
