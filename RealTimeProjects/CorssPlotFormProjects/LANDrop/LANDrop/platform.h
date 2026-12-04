//
//  platform.h
//  LANDrop
//
//  Created by Anussha on 03/12/26.
//

#ifndef platform_h
#define platform_h
#pragma once
#include <iostream>
#include <string>
#include <cstdint>

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <windows.h>
  #define close_socket closesocket
  inline bool wasTimeout() { return WSAGetLastError() == WSAETIMEDOUT; }
#else
  #include <sys/socket.h>
  #include <sys/time.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #include <cerrno>
  #if defined(__APPLE__)
    #include <IOKit/IOKitLib.h>
    #include <CoreFoundation/CoreFoundation.h>
  #endif
  typedef int SOCKET;
  #define INVALID_SOCKET -1
  #define close_socket close
  inline bool wasTimeout() { return errno == EAGAIN || errno == EWOULDBLOCK; }
#endif

inline std::string getOSName() {
#if defined(_WIN32)
    return "Windows";
#elif defined(__APPLE__)
    return "macOS";
#elif defined(__linux__)
    return "Linux";
#else
    return "Unknown OS";
#endif
}

inline std::string getHardwareUUID() {
#if defined(__APPLE__)
    std::string result;
    io_service_t service = IOServiceGetMatchingService(kIOMainPortDefault,
        IOServiceMatching("IOPlatformExpertDevice"));
    if (service) {
        CFStringRef uuid = (CFStringRef)IORegistryEntryCreateCFProperty(
            service, CFSTR("IOPlatformUUID"), kCFAllocatorDefault, 0);
        if (uuid) {
            char buf[128];
            if (CFStringGetCString(uuid, buf, sizeof(buf), kCFStringEncodingUTF8))
                result = buf;
            CFRelease(uuid);
        }
        IOObjectRelease(service);
    }
    return result;
#elif defined(_WIN32)
    char guid[128] = {0};
    DWORD size = sizeof(guid);
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Cryptography",
                     "MachineGuid", RRF_RT_REG_SZ, nullptr, guid, &size) == ERROR_SUCCESS)
        return std::string(guid);
    return "";
#else
    return "";
#endif
}

inline std::string getDeviceId() {
    std::string uuid = getHardwareUUID();
    if (uuid.empty()) return "unknown";
    return uuid.substr(0, 8);
}

inline std::string getDeviceName() {
    char buf[256] = {0};
    std::string host = (gethostname(buf, sizeof(buf)) == 0 && buf[0]) ? buf : "Unknown";
    size_t dot = host.find('.');
    if (dot != std::string::npos) host = host.substr(0, dot);
    return host + " (" + getOSName() + ") " + getDeviceId();
}

#endif /* platform_h */
