#pragma once

#import <Cocoa/Cocoa.h>
#import <Carbon/Carbon.h>

#include "../src/hotkey.h"

#include <cstdint>
#include <functional>
#include <string>

namespace catmac {

// Bidirectional mapping between macOS Carbon hardware keyCodes (kVK_*) and cat::HotkeySpec canonical keys.
inline uint16_t macKeyCodeToCanonical(uint16_t kc) {
    switch (kc) {
        case kVK_ANSI_A: return 'A'; case kVK_ANSI_B: return 'B'; case kVK_ANSI_C: return 'C';
        case kVK_ANSI_D: return 'D'; case kVK_ANSI_E: return 'E'; case kVK_ANSI_F: return 'F';
        case kVK_ANSI_G: return 'G'; case kVK_ANSI_H: return 'H'; case kVK_ANSI_I: return 'I';
        case kVK_ANSI_J: return 'J'; case kVK_ANSI_K: return 'K'; case kVK_ANSI_L: return 'L';
        case kVK_ANSI_M: return 'M'; case kVK_ANSI_N: return 'N'; case kVK_ANSI_O: return 'O';
        case kVK_ANSI_P: return 'P'; case kVK_ANSI_Q: return 'Q'; case kVK_ANSI_R: return 'R';
        case kVK_ANSI_S: return 'S'; case kVK_ANSI_T: return 'T'; case kVK_ANSI_U: return 'U';
        case kVK_ANSI_V: return 'V'; case kVK_ANSI_W: return 'W'; case kVK_ANSI_X: return 'X';
        case kVK_ANSI_Y: return 'Y'; case kVK_ANSI_Z: return 'Z';
        case kVK_ANSI_0: return '0'; case kVK_ANSI_1: return '1'; case kVK_ANSI_2: return '2';
        case kVK_ANSI_3: return '3'; case kVK_ANSI_4: return '4'; case kVK_ANSI_5: return '5';
        case kVK_ANSI_6: return '6'; case kVK_ANSI_7: return '7'; case kVK_ANSI_8: return '8';
        case kVK_ANSI_9: return '9';
        case kVK_F1:  return cat::kKeyF1 + 0;  case kVK_F2:  return cat::kKeyF1 + 1;
        case kVK_F3:  return cat::kKeyF1 + 2;  case kVK_F4:  return cat::kKeyF1 + 3;
        case kVK_F5:  return cat::kKeyF1 + 4;  case kVK_F6:  return cat::kKeyF1 + 5;
        case kVK_F7:  return cat::kKeyF1 + 6;  case kVK_F8:  return cat::kKeyF1 + 7;
        case kVK_F9:  return cat::kKeyF1 + 8;  case kVK_F10: return cat::kKeyF1 + 9;
        case kVK_F11: return cat::kKeyF1 + 10; case kVK_F12: return cat::kKeyF1 + 11;
        case kVK_F13: return cat::kKeyF1 + 12; case kVK_F14: return cat::kKeyF1 + 13;
        case kVK_F15: return cat::kKeyF1 + 14; case kVK_F16: return cat::kKeyF1 + 15;
        case kVK_F17: return cat::kKeyF1 + 16; case kVK_F18: return cat::kKeyF1 + 17;
        case kVK_F19: return cat::kKeyF1 + 18;
        case kVK_Space:         return cat::kKeySpace;
        case kVK_Tab:           return cat::kKeyTab;
        case kVK_Return:        return cat::kKeyReturn;
        case kVK_Escape:        return cat::kKeyEscape;
        case kVK_Delete:        return cat::kKeyBack;
        case kVK_ForwardDelete: return cat::kKeyDelete;
        case kVK_Home:          return cat::kKeyHome;
        case kVK_End:           return cat::kKeyEnd;
        case kVK_PageUp:        return cat::kKeyPageUp;
        case kVK_PageDown:      return cat::kKeyPageDown;
        case kVK_LeftArrow:     return cat::kKeyLeft;
        case kVK_RightArrow:    return cat::kKeyRight;
        case kVK_UpArrow:       return cat::kKeyUp;
        case kVK_DownArrow:     return cat::kKeyDown;
        case kVK_ANSI_Semicolon:    return cat::kKeyOem1;
        case kVK_ANSI_Equal:        return cat::kKeyOemPlus;
        case kVK_ANSI_Comma:        return cat::kKeyOemComma;
        case kVK_ANSI_Minus:        return cat::kKeyOemMinus;
        case kVK_ANSI_Period:       return cat::kKeyOemPeriod;
        case kVK_ANSI_Slash:        return cat::kKeyOem2;
        case kVK_ANSI_Grave:        return cat::kKeyOem3;
        case kVK_ANSI_LeftBracket:  return cat::kKeyOem4;
        case kVK_ANSI_Backslash:    return cat::kKeyOem5;
        case kVK_ANSI_RightBracket: return cat::kKeyOem6;
        case kVK_ANSI_Quote:        return cat::kKeyOem7;
        default: return 0;
    }
}

inline bool canonicalToMacKeyCode(uint16_t key, uint32_t& outKc) {
    switch (key) {
        case 'A': outKc = kVK_ANSI_A; return true; case 'B': outKc = kVK_ANSI_B; return true;
        case 'C': outKc = kVK_ANSI_C; return true; case 'D': outKc = kVK_ANSI_D; return true;
        case 'E': outKc = kVK_ANSI_E; return true; case 'F': outKc = kVK_ANSI_F; return true;
        case 'G': outKc = kVK_ANSI_G; return true; case 'H': outKc = kVK_ANSI_H; return true;
        case 'I': outKc = kVK_ANSI_I; return true; case 'J': outKc = kVK_ANSI_J; return true;
        case 'K': outKc = kVK_ANSI_K; return true; case 'L': outKc = kVK_ANSI_L; return true;
        case 'M': outKc = kVK_ANSI_M; return true; case 'N': outKc = kVK_ANSI_N; return true;
        case 'O': outKc = kVK_ANSI_O; return true; case 'P': outKc = kVK_ANSI_P; return true;
        case 'Q': outKc = kVK_ANSI_Q; return true; case 'R': outKc = kVK_ANSI_R; return true;
        case 'S': outKc = kVK_ANSI_S; return true; case 'T': outKc = kVK_ANSI_T; return true;
        case 'U': outKc = kVK_ANSI_U; return true; case 'V': outKc = kVK_ANSI_V; return true;
        case 'W': outKc = kVK_ANSI_W; return true; case 'X': outKc = kVK_ANSI_X; return true;
        case 'Y': outKc = kVK_ANSI_Y; return true; case 'Z': outKc = kVK_ANSI_Z; return true;
        case '0': outKc = kVK_ANSI_0; return true; case '1': outKc = kVK_ANSI_1; return true;
        case '2': outKc = kVK_ANSI_2; return true; case '3': outKc = kVK_ANSI_3; return true;
        case '4': outKc = kVK_ANSI_4; return true; case '5': outKc = kVK_ANSI_5; return true;
        case '6': outKc = kVK_ANSI_6; return true; case '7': outKc = kVK_ANSI_7; return true;
        case '8': outKc = kVK_ANSI_8; return true; case '9': outKc = kVK_ANSI_9; return true;
        case cat::kKeyF1 + 0:  outKc = kVK_F1;  return true;
        case cat::kKeyF1 + 1:  outKc = kVK_F2;  return true;
        case cat::kKeyF1 + 2:  outKc = kVK_F3;  return true;
        case cat::kKeyF1 + 3:  outKc = kVK_F4;  return true;
        case cat::kKeyF1 + 4:  outKc = kVK_F5;  return true;
        case cat::kKeyF1 + 5:  outKc = kVK_F6;  return true;
        case cat::kKeyF1 + 6:  outKc = kVK_F7;  return true;
        case cat::kKeyF1 + 7:  outKc = kVK_F8;  return true;
        case cat::kKeyF1 + 8:  outKc = kVK_F9;  return true;
        case cat::kKeyF1 + 9:  outKc = kVK_F10; return true;
        case cat::kKeyF1 + 10: outKc = kVK_F11; return true;
        case cat::kKeyF1 + 11: outKc = kVK_F12; return true;
        case cat::kKeyF1 + 12: outKc = kVK_F13; return true;
        case cat::kKeyF1 + 13: outKc = kVK_F14; return true;
        case cat::kKeyF1 + 14: outKc = kVK_F15; return true;
        case cat::kKeyF1 + 15: outKc = kVK_F16; return true;
        case cat::kKeyF1 + 16: outKc = kVK_F17; return true;
        case cat::kKeyF1 + 17: outKc = kVK_F18; return true;
        case cat::kKeyF1 + 18: outKc = kVK_F19; return true;
        case cat::kKeySpace:     outKc = kVK_Space; return true;
        case cat::kKeyTab:       outKc = kVK_Tab; return true;
        case cat::kKeyReturn:    outKc = kVK_Return; return true;
        case cat::kKeyBack:      outKc = kVK_Delete; return true;
        case cat::kKeyDelete:    outKc = kVK_ForwardDelete; return true;
        case cat::kKeyHome:      outKc = kVK_Home; return true;
        case cat::kKeyEnd:       outKc = kVK_End; return true;
        case cat::kKeyPageUp:    outKc = kVK_PageUp; return true;
        case cat::kKeyPageDown:  outKc = kVK_PageDown; return true;
        case cat::kKeyLeft:      outKc = kVK_LeftArrow; return true;
        case cat::kKeyRight:     outKc = kVK_RightArrow; return true;
        case cat::kKeyUp:        outKc = kVK_UpArrow; return true;
        case cat::kKeyDown:      outKc = kVK_DownArrow; return true;
        case cat::kKeyOem1:      outKc = kVK_ANSI_Semicolon; return true;
        case cat::kKeyOemPlus:   outKc = kVK_ANSI_Equal; return true;
        case cat::kKeyOemComma:  outKc = kVK_ANSI_Comma; return true;
        case cat::kKeyOemMinus:  outKc = kVK_ANSI_Minus; return true;
        case cat::kKeyOemPeriod: outKc = kVK_ANSI_Period; return true;
        case cat::kKeyOem2:      outKc = kVK_ANSI_Slash; return true;
        case cat::kKeyOem3:      outKc = kVK_ANSI_Grave; return true;
        case cat::kKeyOem4:      outKc = kVK_ANSI_LeftBracket; return true;
        case cat::kKeyOem5:      outKc = kVK_ANSI_Backslash; return true;
        case cat::kKeyOem6:      outKc = kVK_ANSI_RightBracket; return true;
        case cat::kKeyOem7:      outKc = kVK_ANSI_Quote; return true;
        default: return false;
    }
}

// Convert HotkeySpec into native NSMenuItem keyEquivalent + modifierMask (for crisp Apple-native right-aligned glyph).
inline bool hotkeyToMenuEquivalent(const cat::HotkeySpec& hk, NSString* __autoreleasing* outKeyEq,
                                   NSEventModifierFlags& outModMask) {
    outModMask = 0;
    if (hk.mods & cat::kHotkeyModCtrl)  outModMask |= NSEventModifierFlagControl;
    if (hk.mods & cat::kHotkeyModAlt)   outModMask |= NSEventModifierFlagOption;
    if (hk.mods & cat::kHotkeyModShift) outModMask |= NSEventModifierFlagShift;
    if (hk.mods & cat::kHotkeyModCmd)   outModMask |= NSEventModifierFlagCommand;

    if (hk.key >= 'A' && hk.key <= 'Z') {
        char c = static_cast<char>(hk.key - 'A' + 'a');
        *outKeyEq = [[NSString alloc] initWithBytes:&c length:1 encoding:NSASCIIStringEncoding];
        return true;
    }
    if (hk.key >= '0' && hk.key <= '9') {
        char c = static_cast<char>(hk.key);
        *outKeyEq = [[NSString alloc] initWithBytes:&c length:1 encoding:NSASCIIStringEncoding];
        return true;
    }
    if (hk.key >= cat::kKeyF1 && hk.key <= cat::kKeyF19) {
        unichar uc = static_cast<unichar>(NSF1FunctionKey + (hk.key - cat::kKeyF1));
        *outKeyEq = [NSString stringWithCharacters:&uc length:1];
        return true;
    }
    unichar uc = 0;
    switch (hk.key) {
        case cat::kKeySpace:     uc = ' '; break;
        case cat::kKeyTab:       uc = '\t'; break;
        case cat::kKeyReturn:    uc = '\r'; break;
        case cat::kKeyBack:      uc = NSBackspaceCharacter; break;
        case cat::kKeyDelete:    uc = NSDeleteFunctionKey; break;
        case cat::kKeyHome:      uc = NSHomeFunctionKey; break;
        case cat::kKeyEnd:       uc = NSEndFunctionKey; break;
        case cat::kKeyPageUp:    uc = NSPageUpFunctionKey; break;
        case cat::kKeyPageDown:  uc = NSPageDownFunctionKey; break;
        case cat::kKeyLeft:      uc = NSLeftArrowFunctionKey; break;
        case cat::kKeyRight:     uc = NSRightArrowFunctionKey; break;
        case cat::kKeyUp:        uc = NSUpArrowFunctionKey; break;
        case cat::kKeyDown:      uc = NSDownArrowFunctionKey; break;
        case cat::kKeyOem1:      uc = ';'; break;
        case cat::kKeyOemPlus:   uc = '='; break;
        case cat::kKeyOemComma:  uc = ','; break;
        case cat::kKeyOemMinus:  uc = '-'; break;
        case cat::kKeyOemPeriod: uc = '.'; break;
        case cat::kKeyOem2:      uc = '/'; break;
        case cat::kKeyOem3:      uc = '`'; break;
        case cat::kKeyOem4:      uc = '['; break;
        case cat::kKeyOem5:      uc = '\\'; break;
        case cat::kKeyOem6:      uc = ']'; break;
        case cat::kKeyOem7:      uc = '\''; break;
        default: return false;
    }
    *outKeyEq = [NSString stringWithCharacters:&uc length:1];
    return true;
}

// Zero-permission, zero-keyboard-hook global hotkey backed by native Carbon RegisterEventHotKey.
// Works across all apps and Spaces without Accessibility or Input Monitoring permissions!
class MacGlobalHotkey {
public:
    static constexpr OSType kSignature = 'CCUR';
    static constexpr UInt32 kPauseId   = 1;

    ~MacGlobalHotkey() { destroy(); }

    void setCallback(std::function<void()> onTrigger) {
        onTrigger_ = std::move(onTrigger);
        installHandlerIfNeeded();
    }

    bool registerHotkey(const cat::HotkeySpec& hk) {
        unregister();
        if (!cat::isValidHotkey(hk, true)) return false;
        uint32_t kc = 0;
        if (!canonicalToMacKeyCode(hk.key, kc)) return false;
        installHandlerIfNeeded();

        UInt32 cMods = 0;
        if (hk.mods & cat::kHotkeyModCmd)   cMods |= cmdKey;
        if (hk.mods & cat::kHotkeyModAlt)   cMods |= optionKey;
        if (hk.mods & cat::kHotkeyModCtrl)  cMods |= controlKey;
        if (hk.mods & cat::kHotkeyModShift) cMods |= shiftKey;

        EventHotKeyID hkId{kSignature, kPauseId};
        // kEventHotKeyExclusive avoids silently sharing a hotkey owned by another app when possible.
        OSStatus st = RegisterEventHotKey(kc, cMods, hkId, GetApplicationEventTarget(),
                                          kEventHotKeyExclusive, &hotKeyRef_);
        if (st != noErr || !hotKeyRef_) {
            hotKeyRef_ = nullptr;
            return false;
        }
        return true;
    }

    void unregister() {
        if (hotKeyRef_) {
            UnregisterEventHotKey(hotKeyRef_);
            hotKeyRef_ = nullptr;
        }
    }

    bool isRegistered() const { return hotKeyRef_ != nullptr; }

    void destroy() {
        unregister();
        if (handlerRef_) {
            RemoveEventHandler(handlerRef_);
            handlerRef_ = nullptr;
        }
    }

private:
    static OSStatus carbonCallback(EventHandlerCallRef /*next*/, EventRef event, void* userData) {
        auto* self = static_cast<MacGlobalHotkey*>(userData);
        if (!self) return noErr;
        EventHotKeyID hkId{};
        if (GetEventParameter(event, kEventParamDirectObject, typeEventHotKeyID,
                              nullptr, sizeof(hkId), nullptr, &hkId) == noErr) {
            if (hkId.signature == kSignature && hkId.id == kPauseId && self->onTrigger_) {
                self->onTrigger_();
            }
        }
        return noErr;
    }

    void installHandlerIfNeeded() {
        if (handlerRef_) return;
        EventTypeSpec evSpec{kEventClassKeyboard, kEventHotKeyPressed};
        InstallApplicationEventHandler(&carbonCallback, 1, &evSpec, this, &handlerRef_);
    }

    EventHandlerRef handlerRef_ = nullptr;
    EventHotKeyRef hotKeyRef_   = nullptr;
    std::function<void()> onTrigger_;
};

} // namespace catmac

// Lightweight native macOS frosted recording panel (created on-demand, zero resident memory, zero hooks).
@interface CatHotkeyRecorderPanel : NSPanel <NSWindowDelegate>
@property (nonatomic, assign) std::function<std::string(const cat::HotkeySpec&)>* onAccept;
@property (nonatomic, assign) std::function<void()>* onCancel;
@property (nonatomic, assign) BOOL isEnglish;
@property (nonatomic, assign) BOOL finished;
@property (nonatomic, weak) NSTextField* promptLabel;
@property (nonatomic, weak) NSTextField* errorLabel;
- (void)finishAndClose:(BOOL)cancelled;
- (void)handleKeyEvent:(NSEvent*)event;
@end

@implementation CatHotkeyRecorderPanel

- (BOOL)canBecomeKeyWindow { return YES; }
- (BOOL)canBecomeMainWindow { return YES; }

- (void)finishAndClose:(BOOL)cancelled {
    if (self.finished) return;
    self.finished = YES;
    self.delegate = nil;
    auto* cancelCb = self.onCancel;
    self.onAccept = nullptr;
    self.onCancel = nullptr;
    [self orderOut:nil];
    if (cancelled && cancelCb && *cancelCb) {
        auto cbCopy = *cancelCb;
        cbCopy();
    }
}

- (void)windowDidResignKey:(NSNotification*)notification {
    (void)notification;
    [self finishAndClose:YES];
}

- (void)cancelOperation:(id)sender {
    (void)sender;
    [self finishAndClose:YES];
}

- (void)flagsChanged:(NSEvent*)event {
    if (self.finished || !self.promptLabel) return;
    NSEventModifierFlags flags = event.modifierFlags & NSEventModifierFlagDeviceIndependentFlagsMask;
    std::string preview;
    if (flags & NSEventModifierFlagControl) preview += "\xE2\x8C\x83"; // ⌃
    if (flags & NSEventModifierFlagOption)  preview += "\xE2\x8C\xA5"; // ⌥
    if (flags & NSEventModifierFlagShift)   preview += "\xE2\x87\xA7"; // ⇧
    if (flags & NSEventModifierFlagCommand) preview += "\xE2\x8C\x98"; // ⌘
    if (!preview.empty()) {
        preview += " + …";
        NSString* s = [NSString stringWithUTF8String:preview.c_str()];
        if (s) self.promptLabel.stringValue = s;
    } else {
        self.promptLabel.stringValue = self.isEnglish
            ? @"Press a new shortcut combination…"
            : @"请直接按下新的快捷键组合…";
    }
}

- (BOOL)performKeyEquivalent:(NSEvent*)event {
    if (self.finished || event.type != NSEventTypeKeyDown) return NO;
    [self handleKeyEvent:event];
    return YES;
}

- (void)keyDown:(NSEvent*)event {
    [self handleKeyEvent:event];
}

- (void)handleKeyEvent:(NSEvent*)event {
    if (self.finished || event.isARepeat) return;
    uint16_t kc = event.keyCode;
    if (kc == kVK_Escape) {
        [self finishAndClose:YES];
        return;
    }
    uint16_t canon = catmac::macKeyCodeToCanonical(kc);
    if (cat::isModifierKey(canon)) return;
    if (canon == 0) {
        self.errorLabel.stringValue = self.isEnglish
            ? @"Unsupported key; use ⌘/⌥/⌃/⇧ + key (or F1–F12)."
            : @"该按键不支持，请使用 ⌘/⌥/⌃/⇧ + 普通键（或单按 F1–F12）";
        return;
    }

    NSEventModifierFlags flags = event.modifierFlags & NSEventModifierFlagDeviceIndependentFlagsMask;
    uint32_t mods = 0;
    if (flags & NSEventModifierFlagOption)  mods |= cat::kHotkeyModAlt;
    if (flags & NSEventModifierFlagControl) mods |= cat::kHotkeyModCtrl;
    if (flags & NSEventModifierFlagShift)   mods |= cat::kHotkeyModShift;
    if (flags & NSEventModifierFlagCommand) mods |= cat::kHotkeyModCmd;

    cat::HotkeySpec hk{mods, canon};
    if (!cat::isValidHotkey(hk, true)) {
        self.errorLabel.stringValue = self.isEnglish
            ? @"Use ⌘/⌥/⌃/⇧ + key (or F1–F12); reserved keys excluded."
            : @"需搭配 ⌘/⌥/⌃/⇧ + 普通键（或单按 F1–F12），不可用系统保留键";
        return;
    }
    if (self.onAccept && *self.onAccept) {
        std::string err = (*self.onAccept)(hk);
        if (err.empty()) {
            [self finishAndClose:NO];
        } else {
            NSString* s = [NSString stringWithUTF8String:err.c_str()];
            self.errorLabel.stringValue = s ?: @"";
        }
    }
}

@end

namespace catmac {

class MacHotkeyRecorder {
public:
    ~MacHotkeyRecorder() { close(false); }

    bool isOpen() const { return panel_ != nil && !panel_.finished; }

    void open(bool isEnglish,
              const std::string& currentDisplay,
              bool currentlyEnabled,
              bool excludeCapture,
              std::function<std::string(const cat::HotkeySpec&)> onAccept,
              std::function<void()> onCancel) {
        close(false);
        onAccept_ = std::move(onAccept);
        onCancel_ = std::move(onCancel);

        constexpr CGFloat W = 360.0;
        constexpr CGFloat H = 166.0;

        // Place near top-right menu bar area on the screen containing the pointer
        NSPoint mouseLoc = [NSEvent mouseLocation];
        NSScreen* targetScr = [NSScreen mainScreen];
        for (NSScreen* s in [NSScreen screens]) {
            if (NSPointInRect(mouseLoc, s.frame)) { targetScr = s; break; }
        }
        NSRect vis = targetScr ? targetScr.visibleFrame : NSMakeRect(0, 0, 1440, 900);
        CGFloat x = std::clamp(mouseLoc.x - W * 0.5, vis.origin.x + 12.0,
                               std::max(vis.origin.x + 12.0, vis.origin.x + vis.size.width - W - 12.0));
        CGFloat y = std::clamp(mouseLoc.y - H - 14.0, vis.origin.y + 12.0,
                               std::max(vis.origin.y + 12.0, vis.origin.y + vis.size.height - H - 12.0));

        panel_ = [[CatHotkeyRecorderPanel alloc]
            initWithContentRect:NSMakeRect(x, y, W, H)
                      styleMask:NSWindowStyleMaskBorderless
                        backing:NSBackingStoreBuffered
                          defer:NO];
        panel_.level = kCGPopUpMenuWindowLevel + 1;
        panel_.backgroundColor = [NSColor clearColor];
        panel_.opaque = NO;
        panel_.hasShadow = YES;
        panel_.hidesOnDeactivate = NO;
        panel_.sharingType = excludeCapture ? NSWindowSharingNone : NSWindowSharingReadOnly;
        panel_.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces |
                                    NSWindowCollectionBehaviorTransient |
                                    NSWindowCollectionBehaviorFullScreenAuxiliary;
        panel_.isEnglish = isEnglish ? YES : NO;
        panel_.finished = NO;
        panel_.onAccept = &onAccept_;
        panel_.onCancel = &onCancel_;
        panel_.delegate = panel_;

        NSVisualEffectView* vfx = [[NSVisualEffectView alloc] initWithFrame:NSMakeRect(0, 0, W, H)];
        vfx.material = NSVisualEffectMaterialPopover;
        vfx.blendingMode = NSVisualEffectBlendingModeBehindWindow;
        vfx.state = NSVisualEffectStateActive;
        vfx.wantsLayer = YES;
        vfx.layer.cornerRadius = 12.0;
        vfx.layer.masksToBounds = YES;
        vfx.layer.borderWidth = 0.75;
        vfx.layer.borderColor = [[NSColor separatorColor] CGColor];
        panel_.contentView = vfx;

        auto makeLabel = [&](NSString* text, NSRect rc, CGFloat sz, NSFontWeight wt, NSColor* col) {
            NSTextField* tf = [NSTextField labelWithString:text];
            tf.frame = rc;
            tf.font = [NSFont systemFontOfSize:sz weight:wt];
            tf.textColor = col;
            tf.lineBreakMode = NSLineBreakByTruncatingTail;
            [vfx addSubview:tf];
            return tf;
        };

        makeLabel(isEnglish ? @"Set Pause Shortcut" : @"设置全局暂停快捷键",
                  NSMakeRect(18, H - 36, W - 36, 22), 14.0, NSFontWeightSemibold, [NSColor labelColor]);

        NSString* curDisp = [NSString stringWithUTF8String:currentDisplay.c_str()] ?: @"⌥Q";
        NSString* curLine = isEnglish
            ? [NSString stringWithFormat:@"Current: %@%@", curDisp, currentlyEnabled ? @"" : @" (Disabled)"]
            : [NSString stringWithFormat:@"当前：%@%@", curDisp, currentlyEnabled ? @"" : @"（未启用）"];
        makeLabel(curLine, NSMakeRect(18, H - 58, W - 36, 18), 12.0, NSFontWeightRegular, [NSColor secondaryLabelColor]);

        NSTextField* promptLbl = makeLabel(isEnglish ? @"Press a new shortcut combination…" : @"请直接按下新的快捷键组合…",
                  NSMakeRect(18, H - 88, W - 36, 22), 13.5, NSFontWeightMedium, [NSColor labelColor]);
        panel_.promptLabel = promptLbl;

        NSTextField* errLbl = makeLabel(@"", NSMakeRect(18, H - 110, W - 36, 18),
                                        11.5, NSFontWeightMedium, [NSColor systemRedColor]);
        panel_.errorLabel = errLbl;

        makeLabel(isEnglish ? @"Use ⌘/⌥/⌃/⇧ + key, or a function key (e.g. F1–F12)"
                            : @"需搭配 ⌘/⌥/⌃/⇧ + 普通键，或单按功能键（如 F1–F12）",
                  NSMakeRect(18, 34, W - 36, 16), 11.0, NSFontWeightRegular, [NSColor secondaryLabelColor]);

        makeLabel(isEnglish ? @"Press Esc or click outside to cancel"
                            : @"按 Esc 或点击外部取消",
                  NSMakeRect(18, 14, W - 36, 16), 11.0, NSFontWeightRegular, [NSColor tertiaryLabelColor]);

        [NSApp activateIgnoringOtherApps:YES];
        [panel_ makeKeyAndOrderFront:nil];
    }

    void setExcludeFromCapture(bool exclude) {
        if (panel_) {
            panel_.sharingType = exclude ? NSWindowSharingNone : NSWindowSharingReadOnly;
        }
    }

    void close(bool fireCancel = false) {
        if (panel_) {
            [panel_ finishAndClose:(fireCancel ? YES : NO)];
            panel_ = nil;
        }
    }

private:
    CatHotkeyRecorderPanel* panel_ = nil;
    std::function<std::string(const cat::HotkeySpec&)> onAccept_;
    std::function<void()> onCancel_;
};

} // namespace catmac
