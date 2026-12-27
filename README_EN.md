# CatCursor Native (Ultra-Lightweight Windows Desktop Pet & Animated Cat Cursor)

[简体中文](README.md) | **English**

> Ultra-lightweight (~3–4 MB RAM, 0 MiB VRAM) native C++20 Win32 Windows desktop pet & animated cat cursor — zero .NET, zero WebView2, single portable executable.

Inspired by [SpaceX-Vision/CatCursor](https://github.com/SpaceX-Vision/CatCursor) (MIT License), **CatCursor Native** is a complete ground-up rewrite in **pure C++20 + Win32 API** with a custom analytic anti-aliased 2D vector rasterizer — completely removing the .NET 8 runtime, WPF, and WebView2 (Chromium).

📦 **Portable Download**: Grab the latest `CatCursor.exe` from the **Releases** page on the right and double-click to run — no installer, no runtime dependencies.

---

## Performance & Resource Comparison

| Metric | Original (C# WPF + WebView2) | CatCursor Native (C++20 Win32) |
| --- | --- | --- |
| **Memory (Working Set)** | ~200–350 MB (Chromium + .NET) | **~3–4 MB** (main) + **~0.16 MB** (crash guard) |
| **Dedicated GPU (VRAM)** | ~80–180 MB (fullscreen WebView2 GPU) | **0 MiB** (pure CPU software rendering; no D3D/Vulkan/OpenGL context) |
| **Window Composition** | Full-screen transparent overlay (3840×2160) | Tiny moving click-through layered sprite window (240×240 DIP default) |
| **C: Drive Disk Writes** | ~100+ MB (`%LOCALAPPDATA%\CatCursor\WebView2`) | **0 bytes** (portable config saved beside the executable) |
| **Frame Time (4K 150% DPI)** | Depends on WebView2 compositor | **~1.8 ms/frame**, adaptive refresh up to 120 Hz (drops to 30 Hz when resting) |
| **Binary Size** | ~65 MB+ (+ WebView2 runtime) | **~945 KB** single portable executable |

---

## Quick Start & Tray Menu

1. Double-click `CatCursor.exe` to launch.
2. A minimalist cat icon appears in the Windows system tray:
   - **Double-click tray icon**: Pause & restore the native Windows cursor / resume CatCursor.
   - **Right-click tray icon**: Open the native Windows 11 Fluent cascading tray menu (uses real-time DWM Acrylic backdrop and native rounded corners on Windows 11, follows system dark/light theme automatically, with a clean frosted fallback on Windows 10/7; releases all buffers on close for **0 resident overhead & 0 MiB VRAM**):
     - **Cat Coat (submenu)**: **Black / Orange / Calico / Jianzhou** (default: Calico).
     - **Cat Size (submenu)**: **Small / Medium / Large**.
     - **Cursor Style (submenu)**: `Catnip Wand (Flex)` (elastic green wand, default) / `Catnip Wand (Static)` (low-overhead wand) / `Red Laser Dot` / `Native Windows Cursor` (keeps system cursor; automatically shows matching sticker resize arrows on window borders).
     - **Drag Yarn Ball (submenu)**: `Hide on File Drag` (default — hides the yarn ball during Explorer/desktop file drags while keeping the cursor visible and showing a cute front-paw push pose) / `Always Show` / `Off (Push Pose Only)` (no yarn ball on any drag, Stretch push animation only).
     - **Follow Speed (submenu)**: `Standard (Default)` keeps smooth tracking. `Fast (2×)` doubles the chase and dash speed caps. `Classic (v1.0.0)` restores the original chase and dash behavior for closer tracking, but the cat may jump on sharp flicks. Changes apply immediately and persist without affecting Windows pointer speed or the frame rate cap.
     - **Frame Rate Cap (submenu)**: `Auto (Adaptive)` (up to 120 Hz with CPU headroom) / `60 FPS` / `30 FPS`.
     - **Checkmark Toggles**:
       - **Auto-Pause in Fullscreen** (default on): Automatically hides the cat, restores the system cursor, and unhooks mouse events (0% CPU) during fullscreen / borderless-fullscreen games or videos.
       - **Playful Animations** (default on): Enables all zero-overhead easter-egg animations (loading spinner, triple-click/wake meow, pounce butt-wiggle, big stretch, head shake, paw grooming & tail chase, Ctrl+C note carry / Ctrl+V toss, taskbar edge perch, head-boop startle).
       - **Auto-Fade on Text Select** (default on): Gently fades the cat to ~49% opacity over I-beam text areas and ~23% while drag-selecting text (also hiding the yarn ball so your selection stays unobstructed).
       - **Hide from Screen Capture** (default off): Uses Windows `WDA_EXCLUDEFROMCAPTURE` so the cat, yarn ball, and tray menu stay visible to your eyes but invisible in screenshots, OBS recordings, and screen sharing.
       - **Launch at Startup** (default off): Registers a single per-user value at `HKCU\...\CurrentVersion\Run\CatCursor` (no extra files written).
     - **Language / 语言 (submenu)**: `Auto (System)` (default — follows Windows UI language: Simplified Chinese on Chinese Windows, English on all other systems) / `简体中文` / `English`.
     - **Bottom Actions**: **Pause Cat / Resume Cat** and **Exit**.
3. Settings are stored portably in `preferences.txt` beside `CatCursor.exe` (with an automatic fallback in `HKCU\Software\CatCursor` for read-only folders).

### Interactions

| Action | Cat Behavior |
| --- | --- |
| Move mouse | Cat chases the wand (walks nearby, sprints when far); sits, lies down, and naps (`Zzz`) when idle |
| Left / Right / Middle click | Swats the wand tip with left paw, right paw, or both paws (with comic impact lines) |
| Left-drag on empty space | Wand hides while the cat pushes a 3D rolling yarn ball (rolls away with inertia on release) |
| Scroll wheel | Curls into a ball and rolls forward/backward |
| Resize a window border | Shows matching centered sticker resize arrows while the cat braces both paws and helps tug |
| Fast shake or circle swirl | Cat spins in the matching CW/CCW direction, gets dizzy with swirling eyes and orbiting stars, and tumbles |
| Gentle back-and-forth petting | Purrs in a happy 360° circle with floating hearts |
| Rapid triple-click / wake-up | Opens mouth with tiny fangs and a hand-drawn `MEOW!` comic bubble |
| Flick far away from rest | Crouches low, wiggles its rump in anticipation, then dashes across the screen |
| Idle sitting / waking / after sprint | Occasionally grooms its paw, chases its tail, stretches after waking, or shakes out its fur |
| `Ctrl+C` copy / `Ctrl+V` paste | Hops happily carrying a tiny sticker note in its mouth on copy, and shoves it forward on paste (zero keyboard hook); sits with a head spinner when the OS cursor is busy |
| Rest near taskbar / brisk head poke | Perches along the taskbar swinging its tail; a brisk poke right onto an awake resting cat's head triggers a quick startle hop and arched-back hiss |
| Hover tray icon | Shows live frame rate and worst frame time (`fps ... worstMs ...`) |

---

## Cursor Safety & Recovery

- System cursors are replaced in-memory for the current session only — **no Windows cursor registry keys are modified**.
- Exiting or pausing automatically restores native cursors. A tiny crash-recovery guard process (`CatCursor.exe --guard`, ~0.16 MB RAM, 0% CPU) restores cursors immediately if the main process terminates unexpectedly.
- If both processes are force-killed, double-click `恢复系统指针.bat` or run:
  ```powershell
  .\CatCursor.exe --restore
  ```

---

## Building & Verifying Locally

All build artifacts stay inside `build\` under the project folder (zero `%TEMP%` / C: writes):

```powershell
# Build single-file native CatCursor.exe (requires Visual Studio MSVC toolchain)
powershell -ExecutionPolicy Bypass -File .\build.ps1

# Run full automated self-test (writes test.log in the project directory)
.\CatCursor.exe --self-test

# Export offline pose samples for all coats
.\CatCursor.exe --render-samples build\samples

# Export offline dark/light ZH & EN tray panel previews
.\CatCursor.exe --render-menu build\menu_preview

# Run frame-time & memory benchmark (default 4s, writes bench.log)
.\CatCursor.exe --bench 4
```

---

## License & Credits

- Architecture and interaction design inspired by [SpaceX-Vision/CatCursor](https://github.com/SpaceX-Vision/CatCursor) (MIT License; see `LICENSE-upstream.txt`).
- Licensed under the [MIT License](LICENSE).
