# LANDrop

LANDrop is a command-line tool for sharing between a Mac and a Windows PC on the same local network. It finds the other device automatically, syncs clipboard text in both directions, transfers files, and shows one machine's screen on the other. The same C++ source builds on both systems, and the few operating-system-specific parts are kept in separate code paths.

## Features

| Feature | Mac | Windows | Command |
|---|---|---|---|
| Device discovery | Yes | Yes | `LANDrop` |
| Two-way clipboard sync | Yes | Yes | `watch-both` |
| One-way clipboard sync | Yes | Yes | `watch-server`, `watch-client` |
| One-shot clipboard exchange | Yes | Yes | `server`, `client` |
| File transfer | Yes | Yes | `file-send`, `file-recv` |
| Screen capture (one frame) | Yes | Yes | `capture-test` |
| Screen streaming | Yes | Yes | `stream-send`, `stream-recv` |
| Live screen view | Yes | Yes | `stream-view` |
| Display test | Yes | Yes | `display-test`, `display-file` |
| Windows capture test | No | Yes | `win-capture-test` |

## Requirements

- **Mac:** macOS with Xcode.
- **Windows:** MSYS2 with the UCRT64 g++ compiler (C++17). GDI and GDI+ are part of Windows and need no separate install.
- Both machines must be on the same local network.

## Source files

| File | Purpose |
|---|---|
| `main.cpp` | Parses the command, runs the selected mode |
| `platform.h` | Operating-system differences: sockets, clipboard, device name |
| `Sender.h`, `Receiver.h` | UDP broadcast device discovery |
| `TcpLink.h` | TCP connection, message framing, file transfer |
| `ClipboardWatcher.h` | Detects clipboard changes and ignores text received from the other side |
| `ScreenCapture.h` | Takes one screenshot (macOS `screencapture` or `WinCapture` on Windows) |
| `WinCapture.h` | Windows screenshot using GDI, saved as PNG with GDI+ |
| `FrameSender.h` | Sends screenshot files over one connection |
| `FrameReceiver.h` | Receives screenshot files and keeps the path of the newest one |
| `DisplayWindow.h` | Windows window that shows a PNG (GDI+) |
| `DisplayWindowMac.h`, `DisplayWindowMac.mm` | Mac window that shows a PNG (AppKit) |

## Ports

Device discovery uses UDP port 9999 with broadcast messages. All other traffic uses TCP port 9998. The first time you run LANDrop on Windows, allow it through the firewall on private networks. If the firewall blocks these ports, devices will not find each other.

## Building

### Mac (Xcode)

1. Add `DisplayWindowMac.h` and `DisplayWindowMac.mm` to the LANDrop target.
2. Select the LANDrop target, open **Build Phases**, expand **Link Binary With Libraries**, and add `Cocoa.framework`.
3. Press Cmd+B.

### Windows (MSYS2 UCRT64)

Put all source files in one folder, such as `C:/Projects/LANDrop`, then run:

```
g++ -std=c++17 -static main.cpp -o landrop.exe -lws2_32 -ladvapi32 -lgdiplus -lgdi32
```

All four libraries are needed. Without `-lgdi32`, the link step fails on the GDI functions used by the capture and display code.

The Windows build needs every header listed in the table above in the same folder. If a build reports a missing header, the folder is out of date, so copy the current files from the repo.

## Usage

Run `LANDrop` with no arguments on the Mac, and `landrop.exe` on Windows, from the folder that contains the program. Replace `<ip>` with the other machine's address. Find the Mac's address with `ifconfig | grep "inet 192"` and the Windows address with `ipconfig`.

### Discovery

```
LANDrop
```

Each machine announces itself every two seconds and prints `Found device` when it sees another one. Each device is listed once, with its name, OS, and an 8-character hardware ID, so two machines with the same computer name do not hide each other.

### Clipboard sync

Two-way sync, run on both machines:

```
LANDrop watch-both              (on the machine that waits for the connection)
landrop.exe watch-both <ip>     (on the machine that connects)
```

The waiting machine can be either one. Copy text on either side and it appears on the other. Text is sent as soon as it changes, checked every half second. Text received from the other side is not sent back. If the connection drops, both sides return to waiting or retrying on their own.

One-way sync works the same way with `watch-server` (receives only, no IP needed) and `watch-client <ip>` (sends only).

`server` and `client` do a single exchange and then exit. `server` waits for one message and prints it. `client <ip>` sends the current clipboard once.

### File transfer

Start the receiver first:

```
LANDrop file-recv <save folder>
```

Then send from the other machine:

```
LANDrop file-send <ip> <file>
```

The file keeps its original name, and names with spaces are supported. Files are sent in 64 KB pieces, so large files do not need to fit in memory. The receiver writes to a `.part` file and renames it only when the transfer is complete, so an interrupted transfer leaves no partial file behind. Each run receives one file.

### Screen capture

Take one screenshot:

```
LANDrop capture-test <folder>
landrop.exe capture-test <folder>
```

On Windows, `win-capture-test <folder>` does the same thing as a standalone check. It prints where the file was saved.

On macOS, the first capture may need Screen Recording permission for the app that runs LANDrop (Terminal or Xcode). If the screenshots are blank or the capture fails, check System Settings, then Privacy & Security, then Screen Recording.

### Screen streaming

Start the receiver first, then the sender.

```
LANDrop stream-recv <save folder>
landrop.exe stream-send <ip> <capture folder>
```

The sender takes 30 screenshots, one per second, sends them over one connection, and deletes each local file after sending. The receiver saves every frame into its folder and prints `Saved` for each one. The sender stops after 30 frames.

### Live screen view

Start the viewer first, then the sender.

```
LANDrop stream-view <save folder>
landrop.exe stream-view <save folder>
```

The window shows the newest frame as it arrives. It stays responsive while waiting for the sender, and it can be resized, minimized, or made full screen. Closing the window stops the receiver.

Use `stream-view` with `stream-send` to share one machine's screen with the other. Both directions work.

### Display tests

```
LANDrop display-test
LANDrop display-file <png>
```

`display-test` opens an empty window. `display-file` shows one PNG stretched to the window size. Close the window to exit.

## Typical session

To view the Windows screen on the Mac:

1. On the Mac: `LANDrop stream-view /tmp`
2. On Windows: `landrop.exe stream-send <Mac ip> C:/Projects/LANDrop/WinImg`

To view the Mac screen on Windows, reverse the roles: start `landrop.exe stream-view` on Windows first, then run `LANDrop stream-send <Windows ip> /tmp` on the Mac.

## Limits

- LANDrop works only on the local network. Discovery uses broadcast, which does not cross routers.
- There is no encryption and no password. Use it only on a network you trust.
- Clipboard sync handles text only. Images and files copied to the clipboard are ignored.
- Screen streaming sends one PNG about every second. It is not video, so motion looks choppy. Compressed video is a possible future upgrade.
- The receiver accepts one connection at a time.
- Discovery uses UDP broadcast. Bonjour (mDNS) was considered, but it needs an Apple account, so it was not used.

## Troubleshooting

**Connect failed.** The receiving side must start first, and the IP address must be the current one. Addresses can change when a machine reconnects to the network.

**No devices found.** Check that both machines are on the same network, and that the firewall allows UDP 9999 and TCP 9998.

**Windows build reports a missing header.** The folder does not have the current source files. Copy them again from the repo.

**Mac build reports undefined symbols such as `_NSApp`.** `Cocoa.framework` is not linked to the LANDrop target. Add it under Build Phases.

**Clipboard write failed.** Another program may be holding the clipboard. Copy the text again.
