//
//  main.cpp
//  LANDrop
//
//  Created by Anussha on 03/12/26.
//

#include "platform.h"
#include "Sender.h"
#include "Receiver.h"

int main(int argc, char* argv[]) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cout << "WSAStartup failed\n";
        return 1;
    }
#endif
    
    std::string myName = (argc > 1) ? argv[1] : "Unknown";
    
    Sender sender(myName);
    Receiver receiver;
    
    if (!sender.isReady() || !receiver.isReady()) {
        std::cout << "Setup failed\n";
        return 1;
    }
    
    std::cout << "Running as " << myName << ", listening on port 9999\n";
    sender.announce();
    
    while (true) {
        Event e = receiver.waitOnce();
        
        if (e == Event::Timeout) {
            sender.announce();
        }else if (e == Event::Error) {
            std::cout << "Receive error\n";
            return 1;
        }
    }
    
}
