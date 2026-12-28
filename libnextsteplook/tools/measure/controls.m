// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// Shows GNUstep's controls at fixed places and prints where they are, from the
// screen's upper left corner: name, x, y, width, height.
// Usage: SHOW=controls|menu|frame gnustep-controls (an argument would be a file
// to open)

#import <AppKit/AppKit.h>

@interface Page : NSView
@end

@implementation Page
- (BOOL)isFlipped {
  return YES;
}
- (void)drawRect:(NSRect)rect {
  [[NSColor windowBackgroundColor] set];
  NSRectFill(rect);
}
@end

@interface Rows : NSObject <NSTableViewDataSource>
@end

@implementation Rows
- (NSInteger)numberOfRowsInTableView:(NSTableView *)table {
  (void)table;
  return 3;
}
- (id)tableView:(NSTableView *)table
    objectValueForTableColumn:(NSTableColumn *)column
                          row:(NSInteger)row {
  (void)table;
  (void)column;
  (void)row;
  return @"HI";
}
@end

static NSView *page;
static Rows *rows;

static void place(NSString *name, NSView *view, BOOL on) {
  if ([view respondsToSelector:@selector(setEnabled:)]) {
    [(NSControl *)view setEnabled:on];
  }
  [page addSubview:view];
  if (on && [view respondsToSelector:@selector(cell)] &&
      [(NSControl *)view cell] != nil) {
    // the size GNUstep itself gives it
    const NSSize own = [[(NSControl *)view cell] cellSize];
    printf("size %s %g %g\n", [name UTF8String], own.width, own.height);
  }
  const NSRect frame = [view frame];
  printf("%s%s %g %g %g %g\n", [name UTF8String], on ? "" : "-off",
         frame.origin.x, frame.origin.y, frame.size.width, frame.size.height);
}

static NSButton *button(NSRect frame, NSButtonType type, NSString *title) {
  NSButton *made = [[NSButton alloc] initWithFrame:frame];
  [made setButtonType:type];
  [made setTitle:title];
  return made;
}

static void column(CGFloat x, BOOL on) {
  place(@"button",
        button(NSMakeRect(x + 10, 10, 80, 24), NSMomentaryPushInButton, @"HI"),
        on);
  NSButton *held =
      button(NSMakeRect(x + 100, 10, 80, 24), NSMomentaryPushInButton, @"HI");
  [held highlight:YES];
  place(@"button-pressed", held, on);
  NSButton *set =
      button(NSMakeRect(x + 190, 10, 80, 24), NSPushOnPushOffButton, @"HI");
  [set setState:NSOnState];
  place(@"button-on", set, on);
  NSButton *standard =
      button(NSMakeRect(x + 10, 44, 80, 24), NSMomentaryPushInButton, @"HI");
  [standard setKeyEquivalent:@"\r"];
  [standard setImagePosition:NSImageRight];
  [standard setImage:[NSImage imageNamed:@"common_ret"]];
  [standard setAlternateImage:[NSImage imageNamed:@"common_retH"]];
  place(@"default", standard, on);
  for (int state = 0; state < 3; state++) {
    const NSInteger states[3] = {NSOffState, NSOnState, NSMixedState};
    NSButton *check = button(NSMakeRect(x + 10 + (60 * state), 80, 50, 18),
                             NSSwitchButton, @"HI");
    [check setAllowsMixedState:YES];
    [check setState:states[state]];
    place([NSString stringWithFormat:@"check-%d", state], check, on);
    if (state < 2) {
      NSButton *radio = button(NSMakeRect(x + 10 + (60 * state), 108, 50, 18),
                               NSRadioButton, @"HI");
      [radio setState:states[state]];
      place([NSString stringWithFormat:@"radio-%d", state], radio, on);
    }
  }
  NSTextField *field =
      [[NSTextField alloc] initWithFrame:NSMakeRect(x + 10, 136, 90, 22)];
  [field setStringValue:@"HI"];
  place(@"field", field, on);
  NSPopUpButton *pop_up =
      [[NSPopUpButton alloc] initWithFrame:NSMakeRect(x + 110, 136, 90, 22)
                                 pullsDown:NO];
  [pop_up addItemWithTitle:@"HI"];
  place(@"pop-up", pop_up, on);
  NSPopUpButton *pull_down =
      [[NSPopUpButton alloc] initWithFrame:NSMakeRect(x + 110, 164, 90, 22)
                                 pullsDown:YES];
  [pull_down addItemWithTitle:@"HI"];
  [pull_down addItemWithTitle:@"HO"];
  place(@"pull-down", pull_down, on);
  NSStepper *stepper =
      [[NSStepper alloc] initWithFrame:NSMakeRect(x + 60, 164, 18, 24)];
  place(@"stepper", stepper, on);
  NSComboBox *combo =
      [[NSComboBox alloc] initWithFrame:NSMakeRect(x + 110, 192, 90, 22)];
  [combo setStringValue:@"HI"];
  place(@"combo", combo, on);
  NSSlider *slider =
      [[NSSlider alloc] initWithFrame:NSMakeRect(x + 10, 224, 140, 18)];
  [slider setMaxValue:100];
  [slider setDoubleValue:40];
  place(@"slider", slider, on);
  slider = [[NSSlider alloc] initWithFrame:NSMakeRect(x + 220, 136, 18, 100)];
  [slider setMaxValue:100];
  [slider setDoubleValue:40];
  place(@"slider-upright", slider, on);
  NSProgressIndicator *progress = [[NSProgressIndicator alloc]
      initWithFrame:NSMakeRect(x + 10, 252, 140, 18)];
  [progress setIndeterminate:NO];
  [progress setMaxValue:100];
  [progress setDoubleValue:40];
  place(@"progress", progress, on);
  NSBox *box = [[NSBox alloc] initWithFrame:NSMakeRect(x + 10, 280, 100, 60)];
  [box setTitle:@"HI"];
  place(@"group", box, on);
  box = [[NSBox alloc] initWithFrame:NSMakeRect(x + 120, 300, 100, 2)];
  [box setBoxType:NSBoxSeparator];
  place(@"line", box, on);

  NSScrollView *scroll =
      [[NSScrollView alloc] initWithFrame:NSMakeRect(x + 10, 350, 130, 110)];
  [scroll setHasVerticalScroller:YES];
  [scroll setHasHorizontalScroller:YES];
  [scroll setBorderType:NSBezelBorder];
  NSTableView *table =
      [[NSTableView alloc] initWithFrame:NSMakeRect(0, 0, 200, 300)];
  for (int i = 0; i < 2; i++) {
    NSTableColumn *title = [[NSTableColumn alloc]
        initWithIdentifier:[NSString stringWithFormat:@"%d", i]];
    [[title headerCell] setStringValue:@"HI"];
    [title setWidth:50];
    [table addTableColumn:title];
  }
  [table setDataSource:rows];
  [scroll setDocumentView:table];
  [table reloadData];
  [table selectRowIndexes:[NSIndexSet indexSetWithIndex:1]
      byExtendingSelection:NO];
  place(@"table", scroll, on);
  NSScrollView *text =
      [[NSScrollView alloc] initWithFrame:NSMakeRect(x + 150, 350, 110, 110)];
  [text setHasVerticalScroller:YES];
  [text setBorderType:NSBezelBorder];
  [text setDocumentView:[[Page alloc] initWithFrame:NSMakeRect(0, 0, 80, 300)]];
  place(@"scroll", text, on);
  NSTabView *tabs =
      [[NSTabView alloc] initWithFrame:NSMakeRect(x + 10, 470, 250, 90)];
  for (int i = 0; i < 3; i++) {
    NSTabViewItem *item = [[NSTabViewItem alloc]
        initWithIdentifier:[NSString stringWithFormat:@"%d", i]];
    [item setLabel:@"HI HI"];
    [tabs addTabViewItem:item];
  }
  [tabs selectTabViewItemAtIndex:1];
  place(@"tabs", tabs, on);
}

@interface Main : NSObject <NSApplicationDelegate> {
@public
  NSString *what;
}
@end

@implementation Main
- (void)applicationDidFinishLaunching:(NSNotification *)notification {
  (void)notification;
  const BOOL frame = [what isEqual:@"frame"];
  const CGFloat height = [[NSScreen mainScreen] frame].size.height;
  const NSRect content = frame ? NSMakeRect(100, height - 400, 300, 200)
                               : NSMakeRect(0, height - 600, 600, 600);
  NSWindow *window = [[NSWindow alloc]
      initWithContentRect:content
                styleMask:frame ? (NSTitledWindowMask | NSClosableWindowMask |
                                   NSMiniaturizableWindowMask |
                                   NSResizableWindowMask)
                                : NSBorderlessWindowMask
                  backing:NSBackingStoreBuffered
                    defer:NO];
  [window setTitle:@"HI"];
  page = [[Page alloc]
      initWithFrame:NSMakeRect(0, 0, content.size.width, content.size.height)];
  [window setContentView:page];
  if (!frame) {
    rows = [Rows new];
    column(0, YES);
    column(300, NO);
  }
  if (![what isEqual:@"menu"]) {
    [window makeKeyAndOrderFront:nil];
  }
  static const char *const names[] = {
      "windowBackgroundColor",
      "controlBackgroundColor",
      "controlColor",
      "controlHighlightColor",
      "controlLightHighlightColor",
      "controlShadowColor",
      "controlDarkShadowColor",
      "controlTextColor",
      "disabledControlTextColor",
      "selectedControlColor",
      "selectedTextBackgroundColor",
      "selectedTextColor",
      "selectedMenuItemColor",
      "selectedMenuItemTextColor",
      "selectedKnobColor",
      "knobColor",
      "scrollBarColor",
      "gridColor",
      "headerColor",
      "headerTextColor",
      "keyboardFocusIndicatorColor",
      "windowFrameColor",
      "windowFrameTextColor",
      "textColor",
      "textBackgroundColor",
      "toolTipColor",
      "toolTipTextColor",
  };
  for (size_t i = 0; i < sizeof names / sizeof *names; i++) {
    const SEL selector = sel_registerName(names[i]);
    if (![NSColor respondsToSelector:selector]) {
      continue;
    }
    NSColor *color = [[NSColor performSelector:selector]
        colorUsingColorSpaceName:NSDeviceRGBColorSpace];
    printf("color %s %02X%02X%02X\n", names[i],
           (unsigned)lround([color redComponent] * 255),
           (unsigned)lround([color greenComponent] * 255),
           (unsigned)lround([color blueComponent] * 255));
  }
  fflush(stdout);
}
@end

int main(int argc, char **argv) {
  NSAutoreleasePool *pool = [NSAutoreleasePool new];
  Main *main = [Main new];
  const char *show = getenv("SHOW");
  main->what = [NSString stringWithUTF8String:show ? show : "controls"];
  NSApplication *app = [NSApplication sharedApplication];
  NSMenu *menu = [[NSMenu alloc] initWithTitle:@"HI"];
  NSMenu *more = [[NSMenu alloc] initWithTitle:@"HO"];
  [more addItemWithTitle:@"HI" action:@selector(hide:) keyEquivalent:@""];
  [[menu addItemWithTitle:@"HI HI" action:NULL
            keyEquivalent:@""] setSubmenu:more];
  [menu addItemWithTitle:@"HI HI" action:@selector(hide:) keyEquivalent:@"h"];
  [menu addItemWithTitle:@"HI off"
                  action:@selector(nothing:)
           keyEquivalent:@"o"];
  [[menu addItemWithTitle:@"HI on" action:@selector(hide:)
            keyEquivalent:@""] setState:NSOnState];
  [menu addItemWithTitle:@"Quit"
                  action:@selector(terminate:)
           keyEquivalent:@"q"];
  [app setMainMenu:menu];
  [app setDelegate:main];
  [app run];
  [pool drain];
  return 0;
}
