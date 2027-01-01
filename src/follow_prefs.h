#pragma once

#include "cat_controller.h"
#include "hotkey.h"
#include <istream>

namespace cat {

// Shared tail of the portable preferences file on Windows and macOS.
inline void readFollowPrefs(std::istream& f, bool allowCmd, bool& pauseHotkeyEnabled,
                            HotkeySpec& pauseHotkey, int& followDistance, bool& avoidCursor) {
    long long hkRaw = 0;
    if (f >> hkRaw) {
        bool validHotkey = cat::parseStoredHotkey(hkRaw, pauseHotkeyEnabled, pauseHotkey, allowCmd);
        // Earlier builds stored distance and optional avoidance on lines 15–16.
        // A single ambiguous value (e.g. 120) must preserve the upstream F-key.
        int distancePct = 100, avoid = 1;
        const bool hasDistance = static_cast<bool>(f >> distancePct);
        const bool hasAvoid = hasDistance && static_cast<bool>(f >> avoid);
        const bool legacyPair = hasDistance && !hasAvoid && (distancePct == 0 || distancePct == 1);
        if ((legacyPair || (!hasDistance && !validHotkey)) && hkRaw >= cat::kDistanceMin &&
            hkRaw <= cat::kDistanceMax && hkRaw % cat::kDistanceStep == 0) {
            pauseHotkeyEnabled = false;
            pauseHotkey = cat::kDefaultPauseHotkey;
            followDistance = static_cast<int>(hkRaw);
            if (legacyPair) avoidCursor = distancePct != 0;
        } else {
            if (hasDistance) followDistance = cat::normalizeDistance(distancePct);
            if (hasAvoid && (avoid == 0 || avoid == 1)) avoidCursor = avoid != 0;
        }
    } else {
        pauseHotkeyEnabled = false;
        pauseHotkey = cat::kDefaultPauseHotkey;
    }
}

} // namespace cat
