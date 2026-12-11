//
//  DisplayWindow.h
//  LANDrop
//
//  Created by Anussha on 11/12/26.
//

#ifndef DisplayWindow_h
#define DisplayWindow_h

#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <string>

class DisplayWindow {
public:
    ~DisplayWindow() {
        if (gdiplusToken_) Gdiplus::GdiplusShutdown(gdiplusToken_);
    }
    
    bool create(const char* title, int width, int height) {
        Gdiplus::GdiplusStartupInput input;
        if (Gdiplus::GdiplusStartup(&gdiplusToken_, &input, nullptr) != Gdiplus::Ok) {
            return false;
        }
        
        WNDCLASSA wc = {};
        wc.lpfnWndProc = &DisplayWindow::WndProc;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.lpszClassName = "LANDropDisplay";
        RegisterClassA(&wc);
        
        hwnd_ = CreateWindowExA(0, "LANDropDisplay", title,
                                        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                        CW_USEDEFAULT, CW_USEDEFAULT, width, height,
                                        nullptr, nullptr, wc.hInstance, nullptr);
        return hwnd_ != nullptr;
    }
    
    // Loads a PNG file and draws it stretched to the window's size.
    bool showFrame(const std::string& path) {
        std::wstring wpath(path.begin(), path.end());   // works for plain ASCII paths
        Gdiplus::Image image(wpath.c_str());
        if (image.GetLastStatus() != Gdiplus::Ok) return false;
        
        HDC hdc = GetDC(hwnd_);
        {
            Gdiplus::Graphics graphics(hdc);
            RECT rc;
            GetClientRect(hwnd_, &rc);
            graphics.DrawImage(&image, 0, 0, rc.right - rc.left, rc.bottom - rc.top);
        }
        ReleaseDC(hwnd_, hdc);
        return true;
    }
    
    
    // Handles pending window messages. Returns false when the window is closed.
    bool pump() {
        MSG msg;
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) return false;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        return true;
    }
private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        if (msg == WM_DESTROY) PostQuitMessage(0);
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    HWND hwnd_ = nullptr;
    ULONG_PTR gdiplusToken_ = 0;
};

#endif /* DisplayWindow_h */
