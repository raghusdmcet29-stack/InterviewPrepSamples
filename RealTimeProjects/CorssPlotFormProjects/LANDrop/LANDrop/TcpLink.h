//
//  TcpLink.h
//  LANDrop
//
//  Created by Anussha on 04/12/26.
//

#ifndef TcpLink_h
#define TcpLink_h

#include "platform.h"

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

    bool sendText(const std::string& text) {
            auto sent = send(conn_, text.c_str(), text.size(), 0);
            return sent >= 0 && (size_t)sent == text.size();
        }

        std::string receiveText() {
            char buf[512] = {0};
            auto n = recv(conn_, buf, sizeof(buf) - 1, 0);
            return n > 0 ? std::string(buf, (size_t)n) : std::string();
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
