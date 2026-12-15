//
//  WinCapture.h
//  LANDrop
//
//  Created by Anussha on 15/12/26.
//

#ifndef WinCapture_h
#define WinCapture_h

#include <windows.h>
#include <gdiplus.h>
#include <chrono>
#include <string>

class WinCapture {
public:
    // Saves one screenshot of the primary display as a PNG in 'folder'
    // Returns the full path of the saved file, or an empty string on failure.
    
    static std::string captureToFolder(const std::string& folder) {
        Gdiplus::GdiplusStartupInput input;
        ULONG_PTR token = 0;
        if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok) return "";
        
        int w = GetSystemMetrics(SM_CXSCREEN);
        int h = GetSystemMetrics(SM_CYSCREEN);
        
        HDC screenDC = GetDC(nullptr);
        HDC memDC = CreateCompatibleDC(screenDC);
        HBITMAP bmp = CreateCompatibleBitmap(screenDC, w, h);
        HGDIOBJ oldObj = SelectObject(memDC, bmp);
        
        BitBlt(memDC, 0, 0, w, h, screenDC, 0, 0, SRCCOPY);
        SelectObject(memDC, oldObj);
        ReleaseDC(nullptr, screenDC);
        DeleteDC(memDC);
        
        long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                   std::chrono::system_clock::now().time_since_epoch()).count();
               std::string path = folder + "/frame_" + std::to_string(ms) + ".png";
               std::wstring wpath(path.begin(), path.end());
        
        
        CLSID pngClsid;
        bool ok = false;
        if (getPngEncoder(pngClsid)) {
            Gdiplus::Bitmap image(bmp, nullptr);
            ok = image.Save(wpath.c_str(), &pngClsid, nullptr) == Gdiplus::Ok;
        }
        
        DeleteObject(bmp);
        Gdiplus::GdiplusShutdown(token);
        return ok ? path : "";
    }
    
private:
    // Finds the PNG encoder that GDI+ provides
    static bool getPngEncoder(CLSID& clsid) {
        UINT num = 0, size = 0;
        Gdiplus::GetImageEncodersSize(&num, &size);
        if (size == 0) return false;
        std::vector<BYTE> buffer(size);
        auto* encoders = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buffer.data());
        Gdiplus::GetImageEncoders(num, size, encoders);
        for (UINT i = 0; i < num; i++) {
            if (wcscmp(encoders[i].MimeType, L"image/png") == 0) {
                clsid = encoders[i].Clsid;
                return true;
            }
        }
        return false;
    }
};

#endif /* WinCapture_h */
