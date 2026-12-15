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
#include "FrameReceiver.h"
#ifdef _WIN32
#include <windows.h>
#include "DisplayWindow.h"
#include "WinCapture.h"
#endif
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
              << "  LANDrop client <ip>\n"
              << "  LANDrop win-capture-test <folder>        (Windows only)\n"
              << "  LANDrop display-test                     (Windows only)\n"
              << "  LANDrop display-file <png>               (Windows only)\n"
              << "  LANDrop stream-view <save folder>        (Windows only)\n";
}

bool validArgs(int argc, char* argv[]) {
    if (argc == 1) return true;                 // discovery mode
    std::string mode = argv[1];
    if (mode == "capture-test")     return argc == 3;
    if (mode == "stream-send")      return argc == 4;
    if (mode == "stream-recv")      return argc == 3;
    if (mode == "file-send")        return argc == 4;
    if (mode == "file-recv")        return argc == 3;
    if (mode == "watch-both")       return argc == 2 || argc == 3;
    if (mode == "watch-server")     return argc == 2;
    if (mode == "watch-client")     return argc == 3;
    if (mode == "server")           return argc == 2;
    if (mode == "client")           return argc == 3;
    if (mode == "display-test")     return argc == 2;
    if (mode == "display-file")     return argc == 3;
    if (mode == "stream-view")      return argc == 3;
    if (mode == "win-capture-test") return argc == 3;
    return false;
}

int main(int argc, char* argv[]) {

    if (!validArgs(argc, argv)) {
        printUsage();
        return 1;
    }

    std::string mode = argc > 1 ? argv[1] : "";

    if (!initPlatform()) {
        std::cout << "Network startup failed\n";
        return 1;
    }

#ifdef _WIN32
    if (mode == "win-capture-test") {
        std::string saved = WinCapture::captureToFolder(argv[2]);
        std::cout << (saved.empty() ? "Capture failed\n" : "Saved: " + saved + "\n");
        return saved.empty() ? 1 : 0;
    }
    if (mode == "display-test") {
        DisplayWindow window;
        if (!window.create("LANDrop display test", 640, 480)) {
            std::cout << "Window creation failed\n";
            return 1;
        }
        while (window.pump()) {
            Sleep(10);
        }
        return 0;
    }
    if (mode == "display-file") {
        DisplayWindow window;
        if (!window.create("LANDrop", 640, 480)) {
            std::cout << "Window creation failed\n";
            return 1;
        }
        if (!window.showFrame(argv[2])) {
            std::cout << "Could not load image: " << argv[2] << "\n";
            return 1;
        }
        while (window.pump()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return 0;
    }
    if (mode == "stream-view") {
        std::string saveDir = argv[2];
        if (!std::filesystem::is_directory(saveDir)) {
            std::cout << "Folder not found: " << saveDir << "\n";
            return 1;
        }

        DisplayWindow window;
        if (!window.create("LANDrop Stream", 640, 480)) {
            std::cout << "Window creation failed\n";
            return 1;
        }

        FrameReceiver frames(saveDir);

        // Waiting for the Mac to connect happens on the receiver thread,
        // so the window stays responsive while it waits.
        std::thread receiver([&frames]() {
            if (!frames.waitForSender()) {
                std::cout << "Accept failed\n";
                return;
            }

            while (true) {
                std::string name;
                if (!frames.receive(name)) {
                    std::cout << "Stream ended\n";
                    break;
                }
                std::cout << "Saved " << name << "\n";
            }
        });

        // Main thread: keep the window alive and draw new frames.
        std::string shown;
        while (window.pump()) {
            std::string latest;
            if (frames.getLatest(latest) && latest != shown) {
                if (window.showFrame(latest)) {
                    shown = latest;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        // Window was closed: closing the link should stop the receiver thread.
        frames.close();
        receiver.join();
        return 0;
    }
#else
    if (mode == "win-capture-test" || mode == "display-test" ||
        mode == "display-file" || mode == "stream-view") {
        std::cout << "This mode is only supported on Windows\n";
        return 1;
    }
#endif

    if (mode == "capture-test") {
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

    if (mode == "stream-send") {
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

    if (mode == "stream-recv") {
        std::string saveDir = argv[2];
        if (!std::filesystem::is_directory(saveDir)) {
            std::cout << "Folder not found: " << saveDir << "\n";
            return 1;
        }

        FrameReceiver frames(saveDir);
        if (!frames.waitForSender()) {
            std::cout << "Accept failed\n";
            return 1;
        }

        // The receive loop runs on its own thread.
        std::thread receiver([&frames, &saveDir]() {
            while (true) {
                std::string name;
                if (!frames.receive(name)) {
                    std::cout << "Stream ended\n";
                    break;
                }
                std::cout << "Saved " << saveDir << "/" << name << "\n";
            }
        });
        // Main thread waits here until the receiver thread finishes.
        receiver.join();
        frames.close();
        return 0;
    }

    // File drop modes
    if (mode == "file-recv") {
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

    if (mode == "file-send") {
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
        TcpLink link;

        if (mode == "watch-both") {
            while (true) {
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
                            if (writeClipboardText(text)) {
                                std::cout << "Received: " << text << "\n";
                            } else {
                                std::cout << "Clipboard write failed\n";
                            }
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
