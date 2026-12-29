// The Mac window. It shows the app's pixels and passes along keys and clicks. Nothing else in the project knows about Macs.
//
// This file is Objective-C++, which is C++ plus Apple's way of making and using objects:
//   [window center]            asks "window" to do "center", like window.center() in C++
//   [view tick:timer]          the same, with something handed over, like view.tick(timer)
//   @interface, @implementation  say what a class has, and then how it works, up to @end
//   - (void)tick:              begins one of its functions
#import <Cocoa/Cocoa.h>
#include "app.h"

// Kept here instead of inside PixelView because there's only ever one window.
static App app;
static Canvas canvas;
static NSTimer *timer;  // only exists while something is moving

// The view inside the window. It also hears when the window closes, so the app can quit, and when it's hidden.
@interface PixelView : NSView <NSApplicationDelegate, NSWindowDelegate>
@end

@implementation PixelView
- (id)initWithFrame:(NSRect)frame {
  self = [super initWithFrame:frame];
  app.still = [[NSWorkspace sharedWorkspace] accessibilityDisplayShouldReduceMotion];
  app.finish_moving();  // start with the ice as it should be, instead of freezing over
  [self wake];
  return self;
}
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)event { return YES; }

// Quit when our own window really closes, and only then. There's a shortcut for this, called
// applicationShouldTerminateAfterLastWindowClosed, but macOS also uses it when a window is only hidden,
// and then the app quits by itself. Please don't bring it back.
- (void)windowWillClose:(NSNotification *)note { [NSApp terminate:nil]; }

// The app should never run without a window. So show it once the app has finished launching (any earlier is too soon to
// count on), and again whenever someone clicks the Dock icon.
- (void)applicationDidFinishLaunching:(NSNotification *)note { [self show]; }
- (BOOL)applicationShouldHandleReopen:(NSApplication *)sender hasVisibleWindows:(BOOL)visible { [self show]; return NO; }  // NO: we've handled it
- (void)show {
  if ([[self window] isMiniaturized]) [[self window] deminiaturize:nil];
  [[self window] makeKeyAndOrderFront:nil];
  [NSApp activateIgnoringOtherApps:YES];
}

// Moves the picture forward one frame, and stops the timer when nothing is left to move.
- (void)tick:(NSTimer *)sender {
  app.tick();
  if (app.redraw(canvas)) [self setNeedsDisplay:YES];
  if (!app.moving()) { [timer invalidate]; timer = nil; }
}

// Brings the picture up to date right away, then starts the timer, which calls tick: 15 times a second.
// "Common modes" keeps the picture moving while a menu is open or the window is being resized.
- (void)wake {
  [self tick:nil];
  if (timer || !app.moving()) return;
  timer = [NSTimer timerWithTimeInterval:1.0 / 15 target:self selector:@selector(tick:) userInfo:nil repeats:YES];
  [[NSRunLoop currentRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
}

// The Mac calls this when the window is minimized, fully covered or hidden, and again when it can be seen.
- (void)windowDidChangeOcclusionState:(NSNotification *)note {
  app.visible = ([[self window] occlusionState] & NSWindowOcclusionStateVisible) != 0;
  [self wake];
}

- (void)setFrameSize:(NSSize)size { [super setFrameSize:size]; [self setNeedsDisplay:YES]; }  // the window was resized

// Hands the canvas to the Mac as an image, stretched to fill the window. It's rebuilt each time.
- (void)drawRect:(NSRect)dirty {
  NSBitmapImageRep *image = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL
      pixelsWide:Canvas::W pixelsHigh:Canvas::H bitsPerSample:8 samplesPerPixel:3 hasAlpha:NO isPlanar:NO
      colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:Canvas::W * 3 bitsPerPixel:24];
  unsigned char *out = [image bitmapData];
  for (Color c : canvas.pixels) { *out++ = c >> 16; *out++ = c >> 8 & 255; *out++ = c & 255; }
  [[NSGraphicsContext currentContext] setImageInterpolation:NSImageInterpolationNone];  // keep the pixels sharp
  [image drawInRect:[self bounds]];
}

- (void)keyDown:(NSEvent *)event {
  if ([event modifierFlags] & (NSEventModifierFlagCommand | NSEventModifierFlagControl)) return;  // shortcuts like Command-1 aren't for us
  NSString *letters = [event characters];
  for (NSUInteger i = 0; i < [letters length]; i++) {
    unichar key = [letters characterAtIndex:i];
    if (key == NSDeleteCharacter || key == NSBackspaceCharacter) app.erase();
    else if (key == NSTabCharacter || key == NSCarriageReturnCharacter) app.next_box();
    else if (key == NSBackTabCharacter) app.next_box(-1);
    else app.type(key < 128 ? (char)key : 0);  // keys like the arrows have codes above 127. They only wake the picture.
  }
  [self wake];
}

- (void)mouseDown:(NSEvent *)event {
  NSPoint p = [self convertPoint:[event locationInWindow] fromView:nil];
  NSSize size = [self bounds].size;
  // The Mac counts up from the bottom of the window, and the canvas counts down from the top.
  app.click((int)(p.x * Canvas::W / size.width), (int)((size.height - p.y) * Canvas::H / size.height));
  [self wake];
}
@end

int main() {
  @autoreleasepool {
    NSApplication *mac = [NSApplication sharedApplication];
    [mac setActivationPolicy:NSApplicationActivationPolicyRegular];

    NSMenu *bar = [[NSMenu alloc] init], *menu = [[NSMenu alloc] init];
    NSMenuItem *item = [[NSMenuItem alloc] init];
    [menu addItemWithTitle:@"Close Window" action:@selector(performClose:) keyEquivalent:@"w"];
    [menu addItemWithTitle:@"Hide Thaw" action:@selector(hide:) keyEquivalent:@"h"];
    [menu addItemWithTitle:@"Quit Thaw" action:@selector(terminate:) keyEquivalent:@"q"];
    [item setSubmenu:menu];
    [bar addItem:item];
    [mac setMainMenu:bar];

    NSRect frame = NSMakeRect(0, 0, Canvas::W * 3, Canvas::H * 3);
    static NSWindow *window;  // static, so it lives as long as the app
    window = [[NSWindow alloc] initWithContentRect:frame
        styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
        backing:NSBackingStoreBuffered defer:NO];
    [window setReleasedWhenClosed:NO];
    [window setRestorable:NO];  // ask macOS not to save anything about this window
    [window setTitle:@"Thaw"];
    [window setContentAspectRatio:frame.size];
    [window setContentMinSize:NSMakeSize(Canvas::W * 2, Canvas::H * 2)];
    PixelView *view = [[PixelView alloc] initWithFrame:frame];
    [window setContentView:view];
    [mac setDelegate:view];
    [window setDelegate:view];
    [window makeFirstResponder:view];
    [window center];
    [mac run];  // the window appears once this has finished launching
  }
}
