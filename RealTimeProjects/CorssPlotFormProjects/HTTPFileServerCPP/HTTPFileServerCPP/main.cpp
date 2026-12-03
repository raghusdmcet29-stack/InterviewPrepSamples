//
//  main.cpp
//  HTTPFileServerCPP
//
//  Created by Anussha on 30/11/26.
//
#include <iostream>
#include <sstream>
#include <fstream>
#include <string>
#include <algorithm>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <filesystem>
namespace fs = std::filesystem;

std::string contentTypeFor(const std::string& path) {
    std::size_t dot = path.rfind('.');              // position of the last dot
    if (dot == std::string::npos) {                 // no dot at all
        return "application/octet-stream";
    }
    std::string ext = path.substr(dot + 1);         // everything after the dot
    if (ext == "html") return "text/html";
    if (ext == "txt")  return "text/plain";
    return "application/octet-stream";              // unknown type
}

int main() {
    fs::path root = fs::path("/Users/anussha/served").lexically_normal();

    int serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd < 0) {
        std::cout << "socket failed\n";
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8080);

    if (bind(serverFd, (sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cout << "bind failed\n";
        return 1;
    }

    if (listen(serverFd, 5) < 0) {
        std::cout << "listen failed\n";
        return 1;
    }

    std::cout << "Waiting for a connection on port 8080...\n";

    int clientFd = accept(serverFd, nullptr, nullptr);
    if (clientFd < 0) {
        std::cout << "accept failed\n";
        return 1;
    }

    std::cout << "Client connected\n";

    char buffer[1024]{};
    ssize_t bytesRead = recv(clientFd, buffer, sizeof(buffer) - 1, 0);

    if (bytesRead > 0) {
        std::string request(buffer, bytesRead);

        std::size_t lineEnd = request.find("\r\n");
        std::string requestLine = request.substr(0, lineEnd);

        std::istringstream parts(requestLine);
        std::string method, path, version;
        parts >> method >> path >> version;

        std::cout << "method:  " << method << "\n";
        std::cout << "path:    " << path << "\n";
        std::cout << "version: " << version << "\n";

        fs::path full = (root / path.substr(1)).lexically_normal();
        auto mismatch = std::mismatch(root.begin(), root.end(), full.begin(), full.end());
        bool allowed = (mismatch.first == root.end());

        std::ifstream file(full, std::ios::binary);

        std::string response;
        if (!allowed || !file) {
            std::string body = "Not Found";
            response = "HTTP/1.1 404 Not Found\r\n"
                       "Content-Type: text/plain\r\n"
                       "Content-Length: " + std::to_string(body.size()) + "\r\n"
                       "\r\n" + body;
        } else {
            std::ostringstream contents;
            contents << file.rdbuf();
            std::string body = contents.str();
            std::string type = contentTypeFor(path);
            response = "HTTP/1.1 200 OK\r\n"
                       "Content-Type: " + type + "\r\n"
                       "Content-Length: " + std::to_string(body.size()) + "\r\n"
                       "\r\n" + body;
        }

        send(clientFd, response.data(), response.size(), 0);
    }

    close(clientFd);
    close(serverFd);
    return 0;
}
