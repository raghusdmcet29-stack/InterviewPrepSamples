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
#include <chrono>
#include <ctime>
#include "ClipboardWatcher.h"

// Takes one screenshot into folder, with a unique name made from the time in milliseconds
bool captureScreen(const std::string& folder) {
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    std::string path = folder + "/frame_" + std::to_string(ms) + ".png";
    std::string cmd = "screencapture -x \"" + path + "\"";
    std::cout << "Saving " << path << "\n";
    return std::system(cmd.c_str()) == 0;
}

int main(int argc, char* argv[]) {
    if (!initPlatform()) {
        std::cout << "Network startup failed\n";
        return 1;
    }
    
    if (argc > 1 && std::string(argv[1]) == "capture-test") {
        std::cout << (captureScreen("/Users/anussha/Desktop/images") ? "Captured\n" : "Capture failed\n");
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
