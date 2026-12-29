#import <AppKit/AppKit.h>

// Blood's ui view covers the title bar, so AppKit never sees a double click there.
// Do what the user picked for it in System Settings: zoom, minimise or nothing.
void blood_office_zoom_window(void) {
    dispatch_async(dispatch_get_main_queue(), ^{
        NSWindow *window = NSApp.keyWindow ?: NSApp.mainWindow;
        NSString *action = [NSUserDefaults.standardUserDefaults stringForKey:@"AppleActionOnDoubleClick"];
        if ([action isEqualToString:@"None"]) return;
        if ([action isEqualToString:@"Minimize"]) [window performMiniaturize:nil];
        else [window performZoom:nil];
    });
}
