//
//  DisplayWindowMac.cpp
//  LANDrop
//
//  Created by Anussha on 15/12/26.
//

#include "DisplayWindowMac.h"
#import <Cocoa/Cocoa.h>

struct DisplayWindow::Impl {
    NSWindow* window = nil;
    NSImageView* view = nil;
};

DisplayWindow::DisplayWindow() {}

DisplayWindow::~DisplayWindow() {
    if (impl_) {
        if (impl_->window) [impl_->window close];
        delete impl_;
    }
}

bool DisplayWindow::create(const char* title, int width, int height) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];

        impl_ = new Impl();
        NSRect frame = NSMakeRect(100, 100, width, height);
        NSWindowStyleMask style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                  NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;

        impl_->window = [[NSWindow alloc] initWithContentRect:frame
                                                    styleMask:style
                                                      backing:NSBackingStoreBuffered
                                                        defer:NO];
        [impl_->window setReleasedWhenClosed:NO];
        [impl_->window setTitle:[NSString stringWithUTF8String:title]];

        impl_->view = [[NSImageView alloc] initWithFrame:[[impl_->window contentView] bounds]];
        [impl_->view setImageScaling:NSImageScaleAxesIndependently];   // stretch to fill, like Windows
        [impl_->view setAutoresizingMask:NSViewWidthSizable | NSViewHeightSizable];
        [[impl_->window contentView] addSubview:impl_->view];

        [impl_->window makeKeyAndOrderFront:nil];
        [NSApp activateIgnoringOtherApps:YES];
    }
    return impl_->window != nil;
}

bool DisplayWindow::showFrame(const std::string& path) {
    if (!impl_) return false;
    @autoreleasepool {
        NSImage* image = [[NSImage alloc] initWithContentsOfFile:
                          [NSString stringWithUTF8String:path.c_str()]];
        if (!image) return false;
        [impl_->view setImage:image];
    }
    return true;
}

bool DisplayWindow::pump() {
    if (!impl_) return false;
    @autoreleasepool {
        NSEvent* event;
        // untilDate:[NSDate distantPast] makes this non-blocking, so the loop keeps running
        while ((event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                          untilDate:[NSDate distantPast]
                                             inMode:NSDefaultRunLoopMode
                                            dequeue:YES])) {
            [NSApp sendEvent:event];
        }
    }
    // Returns false once the user closes the window
    return [impl_->window isVisible] || [impl_->window isMiniaturized];
}
