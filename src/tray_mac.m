/* cuikit/tray.h on macOS: an NSStatusItem whose NSMenu is filled again in place from the rows given (also just before
 * it opens: desc.opened). The dot and the warning mark are drawn over the image (a template one follows the menu bar's
 * color with them). Alone, the app is an accessory (no Dock icon, no window) and wakes come through the main queue. */
#import <Cocoa/Cocoa.h>
#include "cuikit/tray.h"

static NSStatusItem *tray_item;
static NSImage *tray_base;
static NSMenu *tray_nsmenu;
static void (*tray_clicked)(int id);
static void (*tray_opened)(void);
static void (*tray_woken)(void);
static void (*tray_reopened)(void);
static bool tray_alone;

@interface KitTrayTarget : NSObject <NSMenuDelegate>
- (void)picked:(NSMenuItem *)sender;
@end
@implementation KitTrayTarget
- (void)picked:(NSMenuItem *)sender { if (tray_clicked) tray_clicked((int)sender.tag); }
- (void)menuNeedsUpdate:(NSMenu *)menu {
    (void)menu;
    if (tray_opened) tray_opened();
}
@end
static KitTrayTarget *tray_target;

/* Alone: opening the app while this process is its only instance reopens this one and makes it a regular app (a Dock
 * icon); back to an accessory, and reopened() starts what the app starts. */
static void tray_stay_accessory(void) {
    if (NSApp.activationPolicy != NSApplicationActivationPolicyAccessory) [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
}

@interface KitTrayDelegate : NSObject <NSApplicationDelegate>
@end
@implementation KitTrayDelegate
- (BOOL)applicationShouldHandleReopen:(NSApplication *)app hasVisibleWindows:(BOOL)visible {
    (void)app; (void)visible;
    tray_stay_accessory();
    if (tray_reopened) tray_reopened();
    return NO;
}
- (void)applicationDidBecomeActive:(NSNotification *)n { (void)n; tray_stay_accessory(); }
@end
static KitTrayDelegate *tray_delegate;

void kit_tray_on_reopen(void (*reopened)(void)) { tray_reopened = reopened; }

static NSString *tray_str(const char *s) { return s ? [NSString stringWithUTF8String:s] ?: @"" : @""; }

bool kit_tray_init(const kit_tray_desc *d) {
    @autoreleasepool {
        if (!d || !d->rgba || d->w <= 0 || d->h <= 0 || d->w > KIT_TRAY_PX || d->h > KIT_TRAY_PX) return false;
        [NSApplication sharedApplication];
        tray_alone = d->alone;
        if (tray_alone) {   /* (beside a window, the window's app keeps its own policy and delegate) */
            [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
            tray_delegate = [KitTrayDelegate new];
            NSApp.delegate = tray_delegate;
        }
        tray_clicked = d->clicked;
        tray_opened = d->opened;
        tray_target = [KitTrayTarget new];
        NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:d->w pixelsHigh:d->h bitsPerSample:8
                                                                   samplesPerPixel:4 hasAlpha:YES isPlanar:NO
                                                                    colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:d->w * 4 bitsPerPixel:32];
        if (!rep) return false;
        memcpy(rep.bitmapData, d->rgba, (size_t)d->w * (size_t)d->h * 4);
        tray_base = [[NSImage alloc] initWithSize:NSMakeSize(d->w / 2.0, d->h / 2.0)];   /* (36 px: 18 points, @2x) */
        [tray_base addRepresentation:rep];
        tray_base.template = d->template_image;
        tray_item = [[NSStatusBar systemStatusBar] statusItemWithLength:NSSquareStatusItemLength];
        if (!tray_item) return false;
        tray_item.button.image = tray_base;
        if (d->tip) tray_item.button.toolTip = tray_str(d->tip);
        tray_nsmenu = [NSMenu new];
        tray_nsmenu.autoenablesItems = NO;
        tray_nsmenu.delegate = tray_target;
        tray_item.menu = tray_nsmenu;
        return true;
    }
}

void kit_tray_state(int state) {
    @autoreleasepool {
        if (!tray_item) return;
        if (state == KIT_TRAY_PLAIN) { tray_item.button.image = tray_base; return; }
        NSImage *base = tray_base;
        NSImage *img = [NSImage imageWithSize:base.size flipped:NO drawingHandler:^BOOL(NSRect r) {
            [base drawInRect:r];
            NSRect mark = NSMakeRect(r.size.width - 7, 0, 7, 7);
            [(base.template ? [NSColor blackColor] : state == KIT_TRAY_DOT ? [NSColor systemRedColor] : [NSColor systemOrangeColor]) setFill];
            if (state == KIT_TRAY_DOT) [[NSBezierPath bezierPathWithOvalInRect:mark] fill];
            else {   /* a small triangle */
                NSBezierPath *p = [NSBezierPath bezierPath];
                [p moveToPoint:NSMakePoint(NSMinX(mark), NSMinY(mark))];
                [p lineToPoint:NSMakePoint(NSMaxX(mark), NSMinY(mark))];
                [p lineToPoint:NSMakePoint(NSMidX(mark), NSMaxY(mark))];
                [p closePath];
                [p fill];
            }
            return YES;
        }];
        img.template = base.template;
        tray_item.button.image = img;
    }
}

void kit_tray_show(bool shown) { if (tray_item) tray_item.visible = shown; }
bool kit_tray_available(void) { return true; }

void kit_tray_close(void) {
    if (!tray_item) return;
    [[NSStatusBar systemStatusBar] removeStatusItem:tray_item];
    tray_item = nil;
    tray_nsmenu = nil;
}

void kit_tray_menu(const kit_tray_item *rows, int n) {
    @autoreleasepool {
        if (!tray_nsmenu) return;
        if (n > KIT_TRAY_ROWS) n = KIT_TRAY_ROWS;
        [tray_nsmenu removeAllItems];   /* (in place: it may be the menu opening now, menuNeedsUpdate) */
        for (int i = 0; i < n; i++) {
            const kit_tray_item *r = &rows[i];
            if (r->separator) { [tray_nsmenu addItem:[NSMenuItem separatorItem]]; continue; }
            NSMenuItem *mi = [[NSMenuItem alloc] initWithTitle:tray_str(r->label) action:r->id ? @selector(picked:) : nil keyEquivalent:@""];
            mi.target = tray_target;
            mi.tag = r->id;
            mi.enabled = r->id && !r->disabled;
            mi.state = r->checked ? NSControlStateValueOn : NSControlStateValueOff;
            mi.indentationLevel = r->child ? 1 : 0;
            if (r->detail) {   /* the detail at the right, dim: a tab stop at the menu's right */
                NSMutableParagraphStyle *ps = [NSMutableParagraphStyle new];
                ps.tabStops = @[ [[NSTextTab alloc] initWithTextAlignment:NSTextAlignmentRight location:300 options:@{}] ];
                NSMutableAttributedString *t = [[NSMutableAttributedString alloc] initWithString:[NSString stringWithFormat:@"%@\t%@", tray_str(r->label), tray_str(r->detail)]
                                                                                       attributes:@{ NSParagraphStyleAttributeName: ps, NSFontAttributeName: [NSFont menuFontOfSize:0] }];
                NSRange dr = [t.string rangeOfString:tray_str(r->detail) options:NSBackwardsSearch];
                if (dr.location != NSNotFound) [t addAttribute:NSForegroundColorAttributeName value:[NSColor secondaryLabelColor] range:dr];
                mi.attributedTitle = t;
            }
            [tray_nsmenu addItem:mi];
        }
    }
}

void kit_tray_run(void (*woken)(void)) {
    tray_woken = woken;
    [NSApp run];
}

static id<NSObject> tray_activity;   /* held while busy (kit_tray_busy): no App Nap */

void kit_tray_busy(bool busy) {
    if (busy == (tray_activity != nil)) return;
    if (busy) tray_activity = [[NSProcessInfo processInfo] beginActivityWithOptions:NSActivityUserInitiatedAllowingIdleSystemSleep
                                                                            reason:@"tray: work going on"];
    else { [[NSProcessInfo processInfo] endActivity:tray_activity]; tray_activity = nil; }
}

void kit_tray_wake(void) {
    dispatch_async(dispatch_get_main_queue(), ^{ if (tray_woken) tray_woken(); });
}

void kit_tray_stop(void) {
    dispatch_async(dispatch_get_main_queue(), ^{
        [NSApp stop:nil];
        /* stop takes effect after an event: post one */
        NSEvent *e = [NSEvent otherEventWithType:NSEventTypeApplicationDefined location:NSZeroPoint modifierFlags:0 timestamp:0
                                    windowNumber:0 context:nil subtype:0 data1:0 data2:0];
        [NSApp postEvent:e atStart:YES];
    });
}

bool kit_tray_confirm(const char *title, const char *text, const char *ok, const char *cancel) {
    @autoreleasepool {
        [NSApp activateIgnoringOtherApps:YES];
        NSAlert *a = [NSAlert new];
        a.messageText = tray_str(title);
        a.informativeText = tray_str(text);
        [a addButtonWithTitle:tray_str(ok)];
        [a addButtonWithTitle:tray_str(cancel)];
        return [a runModal] == NSAlertFirstButtonReturn;
    }
}
