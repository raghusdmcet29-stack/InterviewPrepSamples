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

int main(int argc, char* argv[]) {
    if (!initPlatform()) {
        std::cout << "Network startup failed\n";
        return 1;
    }

    // TCP test mode: "server" on the Mac, "client <ip>" on Windows
    if (argc > 1) {
        std::string mode = argv[1];
        TcpLink link;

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
            link.sendText("hello over TCP from " + getOSName());
            std::cout << "Sent\n";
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
