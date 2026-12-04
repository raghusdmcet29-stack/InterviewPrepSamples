//
//  main.cpp
//  LANDrop
//
//  Created by Anussha on 03/12/26.
//

#include "platform.h"
#include "Sender.h"
#include "Receiver.h"

int main() {
    if (!initPlatform()) {
        std::cout << "Network startup failed\n";
        return 1;
    }

    std::string myName = getDeviceName();
    Sender sender(myName);
    Receiver receiver(myName);

    if (!sender.isReady() || !receiver.isReady()) {
        std::cout << "Setup failed\n";
        return 1;
    }

    std::cout << "Running as " << myName << ", listening on port 9999\n";
    std::cout << "Clipboard before: " << readClipboardText() << std::endl;

    bool ok = writeClipboardText("hello from " + getOSName());
    std::cout << "Clipboard write: " << (ok ? "OK" : "FAILED") << std::endl;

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
