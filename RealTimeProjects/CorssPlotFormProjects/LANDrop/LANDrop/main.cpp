//
//  main.cpp
//  LANDrop
//
//  Created by Anussha on 03/12/26.
//

#include <iostream>
#include <string>

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #define close_socket closesocket
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  typedef int SOCKET;
  #define INVALID_SOCKET -1
  #define close_socket close
#endif

int main(int argc, char* argv[]) {
#ifdef _WIN32
    // Windows needs networking started once before any socket call
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cout << "WSAStartup failed\n";
        return 1;
    }
#endif

    // This machine's name comes from the first command-line word
    std::string myName = (argc > 1) ? argv[1] : "Unknown";

    // Sender socket
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock == INVALID_SOCKET) {
        std::cout << "Could not create socket\n";
        return 1;
    }

    std::cout << "Socket created\n";

    // Allow broadcast
    int yes = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_BROADCAST,
                   reinterpret_cast<const char*>(&yes), sizeof(yes)) < 0) {
        std::cout << "Could not enable broadcast\n";
        close_socket(sock);
        return 1;
    }

    std::cout << "Broadcast enabled\n";

    // Destination: every device on the local network, port 9999
    sockaddr_in destination{};
    destination.sin_family = AF_INET;
    destination.sin_port = htons(9999);
    destination.sin_addr.s_addr = htonl(INADDR_BROADCAST);

    std::cout << "Destination ready\n";

    // Receiver socket: listen on port 9999 from any address
    SOCKET receiver = socket(AF_INET, SOCK_DGRAM, 0);

    if (receiver == INVALID_SOCKET) {
        std::cout << "Could not create receiver\n";
        close_socket(sock);
        return 1;
    }

    sockaddr_in listenAddr{};
    listenAddr.sin_family = AF_INET;
    listenAddr.sin_port = htons(9999);
    listenAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(receiver, reinterpret_cast<sockaddr*>(&listenAddr), sizeof(listenAddr)) < 0) {
        std::cout << "Bind failed\n";
        close_socket(receiver);
        close_socket(sock);
        return 1;
    }

    std::cout << "Listening on port 9999 as " << myName << "\n";

    // Send one broadcast announcement with this machine's name
    std::string message = "LANDrop|" + myName;

    auto sent = sendto(sock,
                      message.c_str(),
                      static_cast<int>(message.size()),
                      0,
                      reinterpret_cast<sockaddr*>(&destination),
                      sizeof(destination));

    if (sent < 0) {
        std::cout << "Send failed\n";
    } else {
        std::cout << "Sent " << sent << " bytes\n";
    }

    // Keep listening. Each round waits for one message.
    char buffer[1024];
    while (true) {
        sockaddr_in from{};
        socklen_t fromLen = sizeof(from);

        auto got = recvfrom(receiver, buffer, sizeof(buffer), 0,
                           reinterpret_cast<sockaddr*>(&from), &fromLen);

        if (got > 0) {
            std::string text(buffer, got);

            // Only handle messages that start with the LANDrop label
            if (text.rfind("LANDrop|", 0) == 0) {
                std::string name = text.substr(8);

                char ip[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &from.sin_addr, ip, sizeof(ip));
                std::cout << "Found device: " << name << " at " << ip << "\n";
            }
        }
    }
}
