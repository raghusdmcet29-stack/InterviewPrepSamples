//
//  platform.h
//  LANDrop
//
//  Created by Anussha on 03/12/26.
//

#ifndef platform_h
#define platform_h

#include <iostream>
#include <string>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <windows.h>
  #define close_socket closesocket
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
#endif

// ---------- Startup and socket helpers ----------

inline bool initPlatform() {
#ifdef _WIN32
    WSADATA wsa;
    return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
#else
    return true;
#endif
}

inline bool wasTimeout() {
#ifdef _WIN32
    return WSAGetLastError() == WSAETIMEDOUT;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK;
#endif
}

// ---------- Device identity ----------

inline std::string getOSName() {
#if defined(_WIN32)
    return "Windows";
#elif defined(__APPLE__)
    return "macOS";
#else
    return "Linux";
#endif
}

inline std::string getHardwareUUID() {
    std::string result;
#if defined(__APPLE__)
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
#elif defined(_WIN32)
    char guid[128] = {0};
    DWORD size = sizeof(guid);
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Cryptography",
                     "MachineGuid", RRF_RT_REG_SZ, nullptr, guid, &size) == ERROR_SUCCESS)
        result = guid;
#endif
    return result;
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

// ---------- Clipboard (same names on every platform) ----------

inline std::string readClipboardText() {
    std::string result;
#if defined(_WIN32)
    if (!OpenClipboard(nullptr)) return result;
    HANDLE h = GetClipboardData(CF_TEXT);
    if (h) {
        char* p = static_cast<char*>(GlobalLock(h));
        if (p) {
            result = p;
            GlobalUnlock(h);
        }
    }
    CloseClipboard();
#elif defined(__APPLE__)
    FILE* pipe = popen("pbpaste", "r");
    if (!pipe) return result;
    char buf[256];
    while (fgets(buf, sizeof(buf), pipe))
        result += buf;
    pclose(pipe);
#endif
    return result;
}

inline bool writeClipboardText(const std::string& text) {
#if defined(_WIN32)
    if (!OpenClipboard(nullptr)) return false;
    EmptyClipboard();
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, text.size() + 1);
    if (!mem) {
        CloseClipboard();
        return false;
    }
    char* dest = static_cast<char*>(GlobalLock(mem));
    memcpy(dest, text.c_str(), text.size() + 1);
    GlobalUnlock(mem);
    SetClipboardData(CF_TEXT, mem);  // Windows now owns this memory
    CloseClipboard();
    return true;
#elif defined(__APPLE__)
    FILE* pipe = popen("pbcopy", "w");
    if (!pipe) return false;
    fwrite(text.data(), 1, text.size(), pipe);
    pclose(pipe);
    return true;
#else
    return false;
#endif
}

#endif /* platform_h */
