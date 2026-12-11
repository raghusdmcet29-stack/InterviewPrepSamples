//
//  main.cpp
//  LANDrop
//
//  Created by Anussha on 03/12/26.
//

#include "platform.h"
#include "Sender.h"
#include "Receiver.h"
#include "TcpLink.h"
#include <chrono>
#include <thread>
#include <mutex>
#include <atomic>
#include <sstream>
#include <ctime>
#include "ClipboardWatcher.h"
#include "ScreenCapture.h"
#include "FrameSender.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>

void printUsage() {
    std::cout << "Usage:\n"
              << "  LANDrop                              (discovery mode)\n"
              << "  LANDrop capture-test <folder>\n"
              << "  LANDrop stream-send <ip> <capture folder>\n"
              << "  LANDrop stream-recv <save folder>\n"
              << "  LANDrop file-send <ip> <file>\n"
              << "  LANDrop file-recv <save folder>\n"
              << "  LANDrop watch-both [ip]\n"
              << "  LANDrop watch-server\n"
              << "  LANDrop watch-client <ip>\n"
              << "  LANDrop server\n"
              << "  LANDrop client <ip>\n";
}

bool validArgs(int argc, char* argv[]) {
    if (argc == 1) return true;                 // discovery mode
    std::string mode = argv[1];
    if (mode == "capture-test")  return argc == 3;
    if (mode == "stream-send")   return argc == 4;
    if (mode == "stream-recv")   return argc == 3;
    if (mode == "file-send")     return argc == 4;
    if (mode == "file-recv")     return argc == 3;
    if (mode == "watch-both")    return argc == 2 || argc == 3;
    if (mode == "watch-server")  return argc == 2;
    if (mode == "watch-client")  return argc == 3;
    if (mode == "server")        return argc == 2;
    if (mode == "client")        return argc == 3;
    return false;
}

int main(int argc, char* argv[]) {
    
    if (!validArgs(argc, argv)) {
            printUsage();
            return 1;
        }
    
    if (!initPlatform()) {
        std::cout << "Network startup failed\n";
        return 1;
    }
    
    
     if (argc == 3 && std::string(argv[1]) == "capture-test")  {
         std::string folder = argv[2];
         if (!std::filesystem::is_directory(folder)) {
             std::cout << "Folder not found: " << folder << "\n";
             return 1;
         }
         ScreenCapture capture(folder);
         std::string path;
         if (capture.capture(path)) {
             std::cout << "Captured " << path << "\n";
         } else {
             std::cout << "Capture failed\n";
         }
         return 0;
    }
    
    if (argc == 4 && std::string(argv[1]) == "stream-send") {
        std::string folder = argv[3];
        if (!std::filesystem::is_directory(folder)) {
            std::cout << "Folder not found: " << folder << "\n";
            return 1;
        }
        
        ScreenCapture capture(folder);
        FrameSender sender(argv[2]);
        
        if (!sender.connect()) {
            std::cout << "Connect failed\n";
            return 1;
        }
        
        for (int i = 0; i < 30; i++) {
            std::string path;
            if (!capture.capture(path)) {
                std::cout << "Capture failed\n";
                break;
            }
            if (!sender.send(path)) {
                std::cout << "Send failed: " << path << "\n";
                break;
            }
            std::cout << "Sent " << path << "\n";
            std::remove(path.c_str());
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        sender.close();
        return 0;
    }
    
    if (argc == 3 && std::string(argv[1]) == "stream-recv") {
        std::string saveDir = argv[2];
        if (!std::filesystem::is_directory(saveDir)) {
            std::cout << "Folder not found: " << saveDir << "\n";
            return 1;
        }

        TcpLink link;
        if (!link.listenAndAccept()) {
            std::cout << "Accept failed\n";
            return 1;
        }

        while (true) {
            std::string name;
            if (!link.receiveFile(saveDir, name)) {
                std::cout << "Stream ended\n";
                break;
            }
            std::cout << "Saved " << saveDir << "/" << name << "\n";
        }

        link.disconnect();
        return 0;
    }

    // File drop modes
    if (argc > 2 && std::string(argv[1]) == "file-recv") {
        std::string saveDir = argv[2];
        TcpLink link;
        if (!link.listenAndAccept()) {
            std::cout << "Accept failed\n";
            return 1;
        }
        std::string name;
        if (!link.receiveFile(saveDir, name)) {
            std::cout << "Receive failed\n";
            return 1;
        }
        std::cout << "Saved " << saveDir << "/" << name << "\n";
        link.disconnect();
        return 0;
    }

    if (argc > 3 && std::string(argv[1]) == "file-send") {
        std::string path = argv[3];
        std::string name = path.substr(path.find_last_of("/\\") + 1);
        TcpLink link;
        if (!link.connectTo(argv[2])) {
            std::cout << "Connect failed\n";
            return 1;
        }
        if (!link.sendFile(path, name)) {
            std::cout << "Send failed: " << path << "\n";
            return 1;
        }
        std::cout << "Sent " << name << "\n";
        link.disconnect();
        return 0;
    }


    // TCP test modes
    if (argc > 1) {
        std::string mode = argv[1];
        TcpLink link;

        if (mode == "watch-both") {

            while(true){

            if (argc > 2) {
                if (!link.connectTo(argv[2])) {
                    std::cout << "Connect failed, retrying in 2 seconds...\n";
                    link.disconnect();
                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    continue;
                }
            } else {
                std::cout << "Waiting for connection on port " << TcpLink::PORT << "...\n";
                if (!link.listenAndAccept()) {
                    std::cout << "Accept failed, listening again...\n";
                    link.disconnect();
                    continue;
                }
            }
            std::cout << "Connected. Copy text on either machine.\n";

            ClipboardWatcher watcher;
            std::mutex watcherLock;
            std::atomic<bool> connected(true);

            // Receive thread
            std::thread receiver([&]() {
                while (true) {
                    std::string text = link.receiveText();
                    if (text.empty()) {
                        std::cout << "Connection closed\n";
                        connected = false;
                        return;
                    }
                    {
                        std::lock_guard<std::mutex> lock(watcherLock);
                        watcher.ignore(text);
                    }
                    if (writeClipboardText(text)) {
                        std::cout << "Received: " << text << "\n";
                    } else {
                        std::cout << "Clipboard write failed\n";
                    }
                }
            });

            // Main loop: runs until the connection closes
            while (connected) {
                std::string text;
                bool changed = false;
                {
                    std::lock_guard<std::mutex> lock(watcherLock);
                    changed = watcher.changed(text);
                }
                if (changed) {
                    link.sendText(text);
                    std::cout << "Sent: " << text << "\n";
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }

            receiver.join();
            link.disconnect();
           std::cout << "Session ended. Waiting to reconnect...\n\n";
        }
    }

        if (mode == "watch-server") {
            std::cout << "Waiting for connection on port " << TcpLink::PORT << "...\n";
            if (!link.listenAndAccept()) {
                std::cout << "Accept failed\n";
                return 1;
            }
            std::cout << "Connected. Waiting for clipboard text...\n";

            ClipboardWatcher watcher;
            while (true) {
                std::string text = link.receiveText();
                if (text.empty()) {
                    std::cout << "Connection closed\n";
                    break;
                }
                if (!writeClipboardText(text)) {
                    std::cout << "Clipboard write failed\n";
                    continue;
                }
                watcher.ignore(text);   // mark as ours so it isn't sent back
                std::cout << "Wrote to clipboard: " << text << "\n";
            }
            link.disconnect();
            return 0;
        }

        if (mode == "watch-client" && argc > 2) {
            if (!link.connectTo(argv[2])) {
                std::cout << "Connect failed\n";
                return 1;
            }
            std::cout << "Connected. Copy text on this machine to send it.\n";
            ClipboardWatcher watcher;
            while (true) {
                std::string text;
                if (watcher.changed(text)) {
                    link.sendText(text);
                    std::cout << "Sent: " << text << "\n";
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
        }

        if (mode == "server") {
            std::cout << "Waiting for connection on port " << TcpLink::PORT << "...\n";
            if (!link.listenAndAccept()) {
                std::cout << "Accept failed\n";
                return 1;
            }
            std::cout << "Received: " << link.receiveText() << "\n";
            link.disconnect();
            return 0;
        }

        if (mode == "client" && argc > 2) {
            if (!link.connectTo(argv[2])) {
                std::cout << "Connect failed\n";
                return 1;
            }
            link.sendText(readClipboardText());
            std::cout << "Sent clipboard\n";
            link.disconnect();
            return 0;
        }
    }

    // Normal mode: discovery
    std::string myName = getDeviceName();
    Sender sender(myName);
    Receiver receiver(myName);

    if (!sender.isReady() || !receiver.isReady()) {
        std::cout << "Setup failed\n";
        return 1;
    }

    std::cout << "Running as " << myName << ", listening on port 9999\n";
    sender.announce();
    while (true) {
        sender.announceIfDue();
        Event e = receiver.waitOnce();
        if (e == Event::Error) {
            std::cout << "Receive error\n";
            return 1;
        }
    }
}
