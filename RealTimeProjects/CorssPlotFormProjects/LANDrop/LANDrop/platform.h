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

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #define close_socket closesocket
  inline bool wasTimeout() { return WSAGetLastError() == WSAETIMEDOUT; }
#else
  #include <sys/socket.h>
  #include <sys/time.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #include <cerrno>
  typedef int SOCKET;
  #define INVALID_SOCKET -1
  #define close_socket close
  inline bool wasTimeout() { return errno == EAGAIN || errno == EWOULDBLOCK; }
#endif

#endif /* platform_h */
