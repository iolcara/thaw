// The Mac window. It shows the app's pixels and passes along keys and clicks. Nothing else in the project knows about Macs.
#import <Cocoa/Cocoa.h>
#include "app.h"

// Kept here instead of inside PixelView because there's only ever one window.
static App app;
static Canvas canvas;
static bool still = false;  // the Mac's "Reduce motion" setting

@interface PixelView : NSView
@end

@implementation PixelView
- (id)initWithFrame:(NSRect)frame {
  self = [super initWithFrame:frame];
// This check, and the objc_arc one below, are for test builds on Linux with a stand-in for Apple's tools.
#ifdef __APPLE__
  still = [[NSWorkspace sharedWorkspace] accessibilityDisplayShouldReduceMotion];
#endif
  app.finish_moving();
  if (!still) [NSTimer scheduledTimerWithTimeInterval:1.0 / 15 target:self selector:@selector(tick:) userInfo:nil repeats:YES];
  return self;
}
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)event { return YES; }

- (void)tick:(NSTimer *)timer { app.tick(); [self setNeedsDisplay:YES]; }
- (void)changed { if (still) app.finish_moving(); [self setNeedsDisplay:YES]; }

// Hands the canvas to the Mac as an image, stretched to fill the window. It's rebuilt every time because the picture keeps moving.
- (void)drawRect:(NSRect)dirty {
  app.draw(canvas);
  NSBitmapImageRep *image = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL
      pixelsWide:Canvas::W pixelsHigh:Canvas::H bitsPerSample:8 samplesPerPixel:3 hasAlpha:NO isPlanar:NO
      colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:Canvas::W * 3 bitsPerPixel:24];
  unsigned char *out = [image bitmapData];
  for (Color c : canvas.pixels) { *out++ = c >> 16; *out++ = c >> 8 & 255; *out++ = c & 255; }
  [[NSGraphicsContext currentContext] setImageInterpolation:NSImageInterpolationNone];  // keep the pixels sharp
  [image drawInRect:[self bounds]];
#if !__has_feature(objc_arc)
  [image release];
#endif
}

- (void)keyDown:(NSEvent *)event {
  NSString *letters = [event characters];
  for (NSUInteger i = 0; i < [letters length]; i++) {
    unichar key = [letters characterAtIndex:i];
    if (key == NSDeleteCharacter || key == NSBackspaceCharacter) app.erase();
    else if (key == NSTabCharacter || key == NSCarriageReturnCharacter) app.next_box();
    else if (key == NSBackTabCharacter) app.next_box(-1);
    // Keys like the arrows have codes above 127.
    else if (key < 128) app.type((char)key);
  }
  [self changed];
}

- (void)mouseDown:(NSEvent *)event {
  NSPoint p = [self convertPoint:[event locationInWindow] fromView:nil];
  NSSize size = [self bounds].size;
  // The Mac counts up from the bottom of the window, and the canvas counts down from the top.
  app.click((int)(p.x * Canvas::W / size.width), (int)((size.height - p.y) * Canvas::H / size.height));
  [self changed];
}
@end

@interface Delegate : NSObject <NSApplicationDelegate>
@end
@implementation Delegate
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender { return YES; }
@end

int main() {
  @autoreleasepool {
    NSApplication *mac = [NSApplication sharedApplication];
    [mac setActivationPolicy:NSApplicationActivationPolicyRegular];
    static Delegate *delegate;  // static, so it lives as long as the app
    delegate = [[Delegate alloc] init];
    [mac setDelegate:delegate];

    NSMenu *bar = [[NSMenu alloc] init], *menu = [[NSMenu alloc] init];
    NSMenuItem *item = [[NSMenuItem alloc] init];
    [menu addItemWithTitle:@"Quit Thaw" action:@selector(terminate:) keyEquivalent:@"q"];
    [item setSubmenu:menu];
    [bar addItem:item];
    [mac setMainMenu:bar];

    NSRect frame = NSMakeRect(0, 0, Canvas::W * 3, Canvas::H * 3);
    NSWindow *window = [[NSWindow alloc] initWithContentRect:frame
        styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
        backing:NSBackingStoreBuffered defer:NO];
    [window setReleasedWhenClosed:NO];
    [window setRestorable:NO];  // ask macOS not to save anything about this window
    [window setTitle:@"Thaw"];
    [window setContentAspectRatio:frame.size];
    [window setContentMinSize:NSMakeSize(Canvas::W * 2, Canvas::H * 2)];
    PixelView *view = [[PixelView alloc] initWithFrame:frame];
    [window setContentView:view];
    [window makeFirstResponder:view];
    [window center];
    [window makeKeyAndOrderFront:nil];
    [mac activateIgnoringOtherApps:YES];
    [mac run];
  }
}
