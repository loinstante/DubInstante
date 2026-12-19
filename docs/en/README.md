# DubInstante — User & Technical Documentation

DubInstante is an open-source video dubbing studio built with **Qt 6 / C++17**, **100% local and AI-free**. It lets voice actors, fandubbers, video editors, and film students play a video, write text on a scrolling rythmo band (up to 4 tracks), record multiple takes with comping, and export the final result via FFmpeg.

This guide covers:
- **Part I — User Guide**: installation, quick start, rythmo band, recording, SMPTE timecode, shortcuts, export, and tablet companion apps.
- **Part II — Technical & Architecture Reference**: codebase layout, Core/GUI/Utils layers, data flow, `.dbi` format, and contribution conventions.

---

## Table of Contents

### Part I — User Guide
1. [Installation & Prerequisites](#installation--prerequisites)
2. [Quick Start](#quick-start)
3. [Interface, Themes & Languages](#interface-themes--languages)
4. [Rythmo Band](#rythmo-band)
5. [Recording, Multiple Takes & Comping](#recording-multiple-takes--comping)
6. [Timecode & SMPTE Format](#timecode--smpte-format)
7. [Configurable Keyboard Shortcuts](#configurable-keyboard-shortcuts)
8. [Audio Output Profiles & Audio/Video Export](#audio-output-profiles--audiovideo-export)
9. [Tablet Companion Apps](#tablet-companion-apps)
10. [Troubleshooting / FAQ](#troubleshooting--faq)

### Part II — Technical & Architecture Reference
11. [Project Structure](#project-structure)
12. [Architecture](#architecture)
13. [Core Layer — Business Logic](#core-layer--business-logic)
14. [GUI Layer — User Interface](#gui-layer--user-interface)
15. [Utils Layer](#utils-layer)
16. [Data Flow & Signals/Slots Wiring](#data-flow--signalsslots-wiring)
17. [Save System (`.dbi` format)](#save-system-dbi-format)
18. [Export Pipeline & External Dependencies](#export-pipeline--external-dependencies)
19. [Coding Conventions](#coding-conventions)
20. [Roadmap](#roadmap)

---

# Part I — User Guide

## Installation & Prerequisites

### Pre-built Packages (recommended)

Published packages (Linux AppImages, Windows, macOS) **bundle `ffmpeg` and `ffprobe`** — no external installation is required to export.

#### Linux (AppImage)
Two AppImage builds are available from the GitHub **Actions** tab:

- `DubInstante_debian_<version>` — built on Ubuntu 22.04, for Debian/Ubuntu-family distributions (Debian, Ubuntu, Mint…).
- `DubInstante_arch_<version>` — built on Arch Linux against current system libraries (Qt Multimedia FFmpeg backend, no GStreamer bundled), for Arch-based and other rolling distributions (Arch, EndeavourOS, Manjaro…). Requires a similarly up-to-date glibc.

Make the file executable and launch it:
```bash
chmod +x DubInstante_*.AppImage
./DubInstante_*.AppImage
```

#### Windows
Pre-built binaries are available as a ZIP archive from the **Actions** tab (CI artifact: `DubInstante_windows_<version>` / `DubInstante-Windows`). Extract the archive and run `DubInstante.exe`.

#### macOS
1. Download the `.dmg` from the **Actions** tab (CI artifact: `DubInstante_macos_<version>`).
2. Open the `.dmg` and drag `DubInstante.app` into your **Applications** folder.
3. Open **Terminal** and run:
   ```bash
   xattr -c /Applications/DubInstante.app
   ```
4. Launch `DubInstante.app` normally.

> **Why step 3?** The app is not signed with an Apple Developer certificate (ad-hoc signing only). macOS flags downloaded unsigned apps as "damaged." Running `xattr -c` clears the quarantine attribute. This is only required on first launch.

### Building from Source

#### Requirements

| Dependency | Version | Purpose |
|-----------|---------|---------|
| **Qt 6** | 6.5+ | Widgets, Multimedia, MultimediaWidgets, OpenGLWidgets, Concurrent, LinguistTools |
| **CMake** | 3.16+ | Build system |
| **C++ compiler** | C++17 | GCC 9+, MSVC 2019+, Clang 10+ |
| **FFmpeg / ffprobe** | 4.4+ | Export only (runtime; `amix` with `normalize=0`) |
| **zip / unzip** | any | Project `.zip` archives (Linux/macOS only, runtime; `tar` / PowerShell on Windows) |
| **GStreamer** | 1.x | Video codec support on Linux (except the Arch flavor) |

#### Linux
```bash
# Install Qt6 + GStreamer codecs + runtime tools
sudo apt install qt6-multimedia-dev libqt6multimediawidgets6 \
    libqt6opengl6-dev libqt6concurrent6 qt6-tools-dev ffmpeg zip unzip \
    gstreamer1.0-libav gstreamer1.0-plugins-good \
    gstreamer1.0-plugins-bad gstreamer1.0-plugins-ugly

# Build
mkdir build && cd build
cmake ..
make -j$(nproc)
./DubInstante
```

#### Building an AppImage Locally
```bash
./deploy/build_appimage.sh          # debian flavor (default)
./deploy/build_appimage.sh arch     # arch flavor
```

---

## Quick Start

The standard dubbing workflow takes 4 steps:

1. **Open a video**: *File → Open a video* (`Ctrl+Shift+O`) to load a local video file (MP4, MKV, MOV, AVI…). Large HD files (50GB+) play directly without transcoding.
2. **Write on the rythmo band**: click the rythmo band and type dialogue text directly in sync with the video.
3. **Record**: arm one or more microphone tracks, then start recording (`Ctrl+R` or the record button).
4. **Export**: *File → Export the dub...* (`Ctrl+E`) to produce the final mixed video using FFmpeg.

### Managing Projects (`.dbi` / `.zip`)

- **Save**: *File → Save .dbi / .zip* (`Ctrl+S`, or `Ctrl+Shift+S` for *Save as...*).
  - **`.dbi`**: lightweight project file (rythmo text, styles, time grids, take metadata and comping, relative video path).
  - **`.zip`**: reopenable portable archive containing the `.dbi`, the video, and every recorded WAV take (stored uncompressed to avoid heavy memory/CPU overhead).
- **Open a project**: *File → Open a project* (`Ctrl+O`) accepts both `.dbi` files and `.zip` archives.
- **Recent files**: *File → Recent files* remembers up to **10** recently opened or saved `.dbi` / `.zip` projects (newest first). Use *Clear recent files* to empty the list. This menu is disabled while recording.
- **Unsaved changes & autosave**: modified projects are marked in the title bar and prompt before closing, loading a project, or opening another video. Autosave to the cache (configurable every 1, 3, 5, 10, or 15 minutes in *Application → Global settings → General*) includes full take metadata and offers crash recovery at startup.

---

## Interface, Themes & Languages

### Visual Themes
Choose the look under *Application → Global settings → General → Visual theme*:
- **Automatic (system)** *(default)*: follows your OS palette at startup.
- **Light Mode**: crisp high-contrast light interface.
- **Premium Dark Mode**: dark studio-friendly interface.

### Multilingual UI & RTL Arabic Support
DubInstante follows your system language or the one picked in *Application → Global settings → General → Language* *(restart required)*:

| Language | Status |
|:---|:---|
| English, Français | Reviewed |
| Español, Português (Brasil), Deutsch, Italiano, 日本語, 简体中文, Русский, العربية | Machine translation (community reviews welcome in `translations/`) |

In **Arabic (`العربية`)**, the interface switches to **right-to-left (RTL)**. The video stage, rythmo band, take timeline, and transport bar intentionally remain **left-to-right (LTR)** so time continues to flow naturally.

---

## Rythmo Band

DubInstante supports up to **4 simultaneous rythmo bands**:
- Add or remove bands via *Rythmo Band → Add a band (+)* / *Remove a band (−)*.
- Adjust scroll speed from **1% to 400%** (default 100%, step ±10%) in the control bar.
- Rendering runs on a decoupled **60 FPS** animation loop with seek debouncing for smooth scrubbing even on huge video files.

### Navigation & Editing
- **Mouse**: click or drag directly on the band to scrub playback.
- **Keyboard**:
  - `←` / `→`: move one character cell along the grid.
  - Typing: inserts/writes text at the cursor.
  - `Esc` *(outside fullscreen recording)*: inserts a space (pushes text forward) and starts playback.
  - `Backspace` / `Delete`: deletes before or after the cursor. (Beyond the end of the text, `Backspace` moves the cursor back.)

### Anti-Domino Editing Mode
Toggle via *Rythmo Band → Anti-domino editing mode* *(enabled by default and persisted across sessions)*:
- **Enabled (recommended for dubbing)**: typing over an existing **space** **replaces** that space instead of shifting all downstream text to the right. Likewise, `Backspace` and `Delete` inside existing text (before the last character) replace the deleted character with a space rather than pulling downstream lines left, preserving sync.
- **Disabled (classic insert mode)**: typing inserts and pushes downstream text right; deleting shifts downstream text left.

> **Tip**: typing at the end of the text or directly over a non-space character still inserts/appends normally (padding with spaces if the cursor is past the end of the string).

### Time Grid (`char_ms`)
Each track stores the duration of one character in milliseconds (`char_ms`) inside the `.dbi` project. Only **fixed-pitch (monospaced)** fonts are offered so each character occupies exactly one cell of the time grid. Changing font size or opening the project on another OS will not shift the sync.

### Customization & Presets
Open *Rythmo Band → Customize* to launch the non-modal dialog with a **live animated preview**:
- Per-track selector (Tracks 1–4).
- **6 built-in presets**: *Classic* (dark text on white), *Dark* (white on dark), *Blue*, *Red*, *Green*, and *Yellow*.
- Fine controls: monospaced font picker, overall size (**10–50**), text color, and background color (with alpha/transparency support).

---

## Recording, Multiple Takes & Comping

### Track Controls
Each track panel in the mixer provides:
- A **record-arm button**.
- A **microphone selector** (saved per track; falls back to the default microphone in *Global settings → Audio & Microphones*).
- A real-time **VU meter**.
- A **volume slider** for monitoring and mixing.

> **Safety guards**: recording is refused if no track is armed or no microphone is selected. While recording, opening a video/project, recent files, and exporting are disabled. Pressing Play/Pause during a take stops the recording cleanly instead of letting audio and video drift out of sync.

### Countdown, Pre-roll & Fullscreen
Under *Application → Global settings → General*:
- **Pre-recording countdown**: configurable (default **3 s**; **0 s** for instant start).
- **Pre-roll before the punch-in**: configurable (default **2 s**; **0 s** to disable). Playback starts earlier so you hear the lead-in; the armed track keeps playing its previous take until the playhead reaches the punch-in point.
- **Fullscreen recording**: toggle *Application → Fullscreen while recording* to display only the video and rythmo bands during recording (`Esc` exits fullscreen).

### Non-Destructive Multi-Take Recording
Recording a new take **never overwrites** previous ones:
- Every take is preserved in the project.
- A new take is heard only over its own recorded range (punch-in).
- Stop recording with `Space` (or the stop button); takes are validated and previews reload once the WAV file is finalized.

### Take Timeline & Comping
Below the video sits the resizable **take timeline**:
- **Expand / collapse a track**: click the track header on the left to show each take on its own lane (newest on top).
- **Select the active take**: click directly inside an unfolded take region to make it the heard take in that comp region.
- **Add a comp cut**: move the playhead and press `S` *(configurable)*, or **right-click → Cut here**.
- **Context menu (right-click)**:
  - *Cut here* / *Remove the cut* (on the comp lane).
  - *Use this take here* (on an unfolded take lane).
  - *Delete take N…* (with confirmation).
- **Timeline navigation**:
  - `Ctrl + Wheel`: horizontal zoom centered on the cursor.
  - `Shift + Wheel` (or horizontal scroll): horizontal pan.
  - **Double-click the ruler**: reset zoom to fit the whole video.

### Undo / Redo
Available from the **Edit** menu or via `Ctrl+Z` / `Ctrl+Shift+Z`:
- Typing on a rythmo band (grouped until a pause).
- Recordings (undoing a recording restores the previous take).
- Comp edits (cuts, take choices, deletions).
- Adding or removing a rythmo band.

---

## Timecode & SMPTE Format

By default, the transport bar displays elapsed time in **`MM:SS`** format (or **`HH:MM:SS`** for videos longer than one hour).

For frame-accurate studio work, toggle **Application → SMPTE timecode (HH:MM:SS:FF)**:
- Switches the time readout to **`HH:MM:SS:FF`** (hours, minutes, seconds, frames).
- Frame numbers (*FF*) stay **synced to the video's detected FPS** (falling back to **25 fps** when unknown).
- The setting persists across sessions.

---

## Configurable Keyboard Shortcuts

All shortcuts can be customized in **Application → Global settings → Keyboard Shortcuts**, grouped into 4 categories (*Video Controls*, *Recording*, *Audio Controls*, *Project*).

- Click a shortcut button and press your desired key or combination (`Esc` is bindable; click the button again to cancel capture).
- Click `×` to clear a shortcut.
- If a key conflicts with another action, you are prompted to reassign it and free the other action.
- Use **Restore default shortcuts** to reset everything.

> **Note**: `Space` intentionally serves both *Play / Pause* and *Stop recording* — during a take it stops recording and hands the key back afterwards. New default shortcuts never steal a key the user already assigned to another action.

| Category | Action | Default Shortcut |
|:---|:---|:---|
| **Video** | Play / Pause | `Space` |
| **Video** | Frame back / forward | `←` / `→` |
| **Video** | Seek back / forward 5 seconds | `Shift+←` / `Shift+→` |
| **Video** | Go to start | `Home` |
| **Video** | Fullscreen (window) | `F11` |
| **Recording** | Start recording | `Ctrl+R` |
| **Recording** | Stop recording | `Space` (`Esc` exits fullscreen recording) |
| **Recording** | Add a comp cut | `S` |
| **Recording** | Undo / Redo | `Ctrl+Z` / `Ctrl+Shift+Z` |
| **Audio** | Volume up / down | `↑` / `↓` |
| **Audio** | Mute / Unmute | `M` |
| **Project** | Open a project | `Ctrl+O` |
| **Project** | Open a video | `Ctrl+Shift+O` |
| **Project** | Save the project | `Ctrl+S` |
| **Project** | Save as... | `Ctrl+Shift+S` |
| **Project** | Export the dub | `Ctrl+E` |
| **Rythmo band** | Insert space & play *(when not recording)* | `Esc` |

---

## Audio Output Profiles & Audio/Video Export

### Quick Audio Output Profiles
Under *Application → Global settings → Audio & Microphones*, define labeled **preferred output profiles** (headphones, studio monitors, etc.). Switch between them instantly from the **Audio** menu (device names containing parentheses, common on Windows, are preserved safely).

### Export Dialog (*File → Export the dub...*, `Ctrl+E`)

DubInstante uses **FFmpeg** (bundled in official packages; ≥ 4.4 required for source builds) and builds an exact filter graph matching your comp (`adelay`/`atrim` per segment, `amix` with `normalize=0` so user volumes are respected without attenuation). The graph is passed via a temporary script file (`-/filter_complex` on FFmpeg 7+, `-filter_complex_script` on older versions) so heavily comped projects never hit Windows command-line limits.

#### Basic Mode
- **Container format**: `MP4`, `MKV`, `MOV`, `AVI`.
- **Resolution**: Original (no scaling), Full HD (1080p), HD (720p).
- **Video quality**: Fast (CRF 26), Standard recommended (CRF 21), High (CRF 16).
- **Audio quality**: Economy (128 kbps), Standard (192 kbps), Superior (256 kbps), Studio (320 kbps).

#### Expert Mode (*Enable Expert Mode — sound & video engineer*)
Organized into 3 tabs:
1. **Streams & Codecs**: container (`MP4`, `MKV`, `MOV`, `AVI`), video codec (`H.264 / libx264`, `HEVC / libx265`, `VP9 / libvpx-vp9`, `ProRes`, `No encoding / copy`), audio codec (`AAC`, `MP3 / libmp3lame`, `AC-3`, `PCM 16-bit`, `PCM 24-bit`, `No encoding / copy`).
2. **Picture & Quality**: resolution (Original, 4K, 2K, 1080p, 720p, 576p PAL, 480p NTSC, Custom with locked aspect ratio), rate control (CRF 0–51 or target bitrate 1–150 Mbps), speed preset (`ultrafast` through `placebo`).
3. **Audio & Flags**: audio bitrate (32–512 kbps), sample rate (Original, 44.1 kHz, 48.0 kHz, 96.0 kHz), custom FFmpeg flags.

#### Shared Options
- **Time range**: *Whole project (full video)* or *Last recording only* (exports the matching video excerpt).
- **Volume mix**: adjust original video audio (0–200%) and each voice track, with individual mute buttons.
- **Cancel & cleanup**: a **Cancel** button stops an active export; partial output files from failed or cancelled runs are deleted automatically.

---

## Tablet Companion Apps

DubInstante includes two native tablet companion apps for mobile dubbing:

### Android Tablet (`src/tablet`)
A high-performance native **Kotlin** and **Jetpack Compose** app interfacing with a C++ engine via **JNI**:
- Animated startup splash, video playback with seek coalescing (`SeekCoalescer`), customizable rythmo band that stays above the soft keyboard while editing.
- Native microphone capture (`AndroidAudioRecorder`) and FFmpeg-powered video/audio export (`AndroidExportService` / RxFFmpeg).
- **GitHub Actions CI**: artifact `DubInstante-Tablet-debug` produced by `.github/workflows/android.yml`.
- **Local build**: open `src/tablet` in **Android Studio** or run:
  ```bash
  cd src/tablet
  ./gradlew assembleDebug
  ```
  Output APK: `src/tablet/app/build/outputs/apk/debug/app-debug.apk`.

### iPadOS (`src/ipad`)
A native **Swift / SwiftUI** app (`DubInstante.xcodeproj`) powered by **AVFoundation**:
- Smooth video playback (`VideoPlayerService`), isolated playback clock (`PlaybackClock`), customizable rythmo band (`RythmoBandView`, `StyleCustomizationSheet`), and desktop-aligned brand theme.
- Microphone recording (`AudioRecordingService`) and dubbed video composition/export (`VideoExportService`).
- **GitHub Actions CI**: workflow `.github/workflows/ios.yml` packages the `DubInstante-iPadOS-ipa` artifact (ad-hoc / Developer Mode).
- **Local build**: open `src/ipad/DubInstante.xcodeproj` in **Xcode** on macOS.

---

## Troubleshooting / FAQ

- **macOS says "DubInstante is damaged"**: run `xattr -c /Applications/DubInstante.app` in Terminal after dragging the app into *Applications*.
- **`GStreamer-CRITICAL` crash on Arch / EndeavourOS / Manjaro**: make sure to download `DubInstante_arch_<version>.AppImage` (FFmpeg backend), not the `debian` variant.
- **FFmpeg or ffprobe missing**: official packages bundle both tools. When building from source, install `ffmpeg` (≥ 4.4) and ensure it is in your `PATH`.
- **Language change did not apply**: restart DubInstante after changing *Language* in Global settings.
- **Cannot start recording**: ensure at least one track is **armed**, a **microphone** is selected on it, and no export is currently running.
- **Export or `.zip` archive fails**: check free disk space on the destination volume (archiving pre-checks available space).

---

# Part II — Technical & Architecture Reference

## Project Structure

```
DubInstante/
├── main.cpp                         # Entry point
├── CMakeLists.txt                   # Build system (CMake + Qt6)
├── resources.qrc                    # Qt resources (icons, styles, translations)
├── translations/                    # Qt Linguist (.ts) files — 10 languages
├── src/
│   ├── core/                        # Business logic — NO UI dependencies
│   │   ├── Constants.h              # MAX_TRACKS = 4
│   │   ├── PlaybackEngine.h/cpp     # Video/audio playback (wraps QMediaPlayer)
│   │   ├── RythmoManager.h/cpp      # Multi-track text & style store
│   │   ├── AudioRecorder.h/cpp      # Mic recording & VU level monitoring
│   │   ├── TakeTrack.h/cpp          # Multi-take & comping model
│   │   ├── TrackPlayer.h/cpp        # Per-track take segment playback
│   │   ├── ExportService.h/cpp      # FFmpeg subprocess & audio filter graph
│   │   ├── FFmpegFrameExtractor.h/cpp # Thread-safe frame extractor
│   │   ├── SaveManager.h/cpp        # .dbi v2 serialization & ZIP archiving
│   │   └── SettingsManager.h/cpp    # Persistent QSettings singleton
│   ├── gui/                         # Passive UI widgets
│   │   ├── MainWindow.h/cpp         # Main window — wiring hub
│   │   ├── VideoWidget.h/cpp        # OpenGL video renderer
│   │   ├── RythmoWidget.h/cpp       # Single rythmo band renderer & editor
│   │   ├── RythmoOverlay.h/cpp      # Container for 1–4 RythmoWidgets
│   │   ├── TrackWidget.h/cpp        # Audio track panel (arm, device, gain)
│   │   ├── TakeTimeline.h/cpp       # Take timeline & comping widget
│   │   ├── AudioMeterWidget.h/cpp   # Real-time VU meter
│   │   ├── TrackSettingsDialog.h/cpp# Rythmo customization dialog
│   │   ├── GlobalSettingsDialog.h/cpp# Global preferences, audio & shortcuts
│   │   ├── ExportDialog.h/cpp       # Basic / Expert export dialog
│   │   ├── Palette.h                # Brand color palette
│   │   └── ClickableSlider.h        # Custom click-to-seek slider
│   ├── utils/                       # Shared utilities
│   │   └── TimeFormatter.h/cpp      # ms → "MM:SS", "HH:MM:SS.mmm", SMPTE
│   ├── tablet/                      # Android tablet app (Kotlin/Compose + JNI)
│   └── ipad/                        # iPadOS tablet app (Swift/SwiftUI)
├── deploy/
│   └── build_appimage.sh            # AppImage packaging script (debian / arch)
├── docs/
│   ├── en/README.md                 # This file
│   └── fr/README.md                 # French version
└── .github/workflows/
    ├── main.yml                     # Desktop CI: Windows + macOS + Linux (debian/arch)
    ├── android.yml                  # Android tablet APK CI
    ├── ios.yml                      # iPadOS IPA CI
    └── test-macos.yml               # macOS smoke test
```

---

## Architecture

### The Golden Rule

> **Core classes NEVER include GUI headers. GUI classes NEVER contain business logic.**

| Layer | Directory | Responsibility | Depends on |
|-------|-----------|----------------|------------|
| **Core** | `src/core/` | Calculations, I/O, encoding, persistence | Qt Core modules only |
| **GUI** | `src/gui/` | Passive rendering & user input | Core (signals/slots) |
| **Utils** | `src/utils/` | Shared helper functions | Qt Core |

`MainWindow` is the **wiring hub**: it creates Core and GUI objects and connects them via signals/slots.

### Component Dependency Diagram

```
┌──────────────────────────────────────────────────────┐
│                     MainWindow                        │
│                  (creates & wires)                     │
├──────────────────┬───────────────────────────────────┤
│   CORE (owns)    │          GUI (owns)                │
│                  │                                    │
│  PlaybackEngine ─┼──→ VideoWidget                     │
│        │         │                                    │
│        ▼         │                                    │
│  RythmoManager ──┼──→ RythmoOverlay                   │
│                  │      └── RythmoWidget (1..4)       │
│                  │                                    │
│  TakeTrack /     │                                    │
│  TrackPlayer   ──┼──→ TakeTimeline (takes & comp)     │
│  AudioRecorder ──┼──→ TrackWidget (1..4)              │
│                  │                                    │
│  ExportService   │    ExportDialog                    │
│  SaveManager     │    GlobalSettingsDialog            │
│  SettingsManager │    TrackSettingsDialog             │
└──────────────────┴───────────────────────────────────┘
```

---

## Core Layer — Business Logic

### `PlaybackEngine` (`src/core/PlaybackEngine.h/cpp`)
Wraps `QMediaPlayer` + `QAudioOutput`. It is the **heartbeat** of the app — every other component synchronizes off `positionChanged(qint64)`.

| Method | Description |
|--------|-------------|
| `openFile(QUrl)` | Loads a video file |
| `play()` / `pause()` / `stop()` | Playback control |
| `seek(qint64 ms)` | Seeks to timestamp |
| `setVolume(float)` | 0.0 – 1.0 |
| `setVideoSink(QVideoSink*)` | Connects to `VideoWidget` |

**Key signals**: `positionChanged(qint64)`, `durationChanged(qint64)`, `playbackStateChanged(...)`, `frameExtracted(...)`, `errorOccurred(QString)`.

### `RythmoManager` (`src/core/RythmoManager.h/cpp`)
Multi-track store (up to `MAX_TRACKS = 4`) for track text and styles (`RythmoTrackStyle`: font, colors, global size). Driven by `RythmoWidget` via `setText()` / `setTrackStyle()`.

### `AudioRecorder` (`src/core/AudioRecorder.h/cpp`)
Wraps `QMediaCaptureSession` + `QMediaRecorder` + `QAudioInput`. One instance per track: device enumeration (`availableDevices()`), selection, gain, WAV recording, and real-time VU metering (`levelChanged(float)`).

### `TakeTrack` & `TrackPlayer` (`src/core/TakeTrack.h/cpp`, `src/core/TrackPlayer.h/cpp`)
`TakeTrack` holds recorded takes and comp regions for a track; `TrackPlayer` plays back the active audible segments synced to the playhead.

### `ExportService` (`src/core/ExportService.h/cpp`)
Builds and runs the FFmpeg subprocess:
- `clipSegments(...)` trims segments to the exported time range.
- `buildAudioGraph(...)` emits the `-filter_complex` graph (`adelay`/`atrim`, `amix normalize=0`).
- `buildFFmpegArgs(...)` passes the graph via a script file (`-/filter_complex` for FFmpeg 7+, `-filter_complex_script` otherwise).
- `toolPath("ffmpeg"|"ffprobe")` prefers binaries shipped beside the executable.
- Signals: `progressChanged(int)` (0–100) and `exportFinished(bool, QString)`.

### `SaveManager` (`src/core/SaveManager.h/cpp`)
Atomic `.dbi` (v2) serialization with SHA-256 verification, background `.zip` archiving/extraction, strict project-root path confinement (`resolveProjectPath`), and value clamping (`sanitize`).

### `SettingsManager` (`src/core/SettingsManager.h/cpp`)
`QSettings` singleton storing theme, language, recent projects (max 10), SMPTE timecode toggle, anti-domino mode, countdown, pre-roll, autosave, mic/output profiles, and shortcuts (with one-time migration for changed defaults).

---

## GUI Layer — User Interface

- **`MainWindow`** (`src/gui/MainWindow.h/cpp`): wiring hub, menus, `QUndoStack`, shortcuts, fullscreen container.
- **`VideoWidget`** (`src/gui/VideoWidget.h/cpp`): `QOpenGLWidget` video renderer using `QVideoSink`, preserving aspect ratio.
- **`RythmoWidget`** (`src/gui/RythmoWidget.h/cpp`): 60 FPS scrolling band renderer, `char_ms` time grid, seek debouncing, direct typing, and anti-domino editing.
- **`RythmoOverlay`** (`src/gui/RythmoOverlay.h/cpp`): container managing 1–4 `RythmoWidget` instances.
- **`TrackWidget`** (`src/gui/TrackWidget.h/cpp`): audio track panel (arm, device selector, VU meter, volume).
- **`TakeTimeline`** (`src/gui/TakeTimeline.h/cpp`): take lanes & comping widget (expand/collapse, cuts, zoom/pan, context menu).
- **`TrackSettingsDialog`** (`src/gui/TrackSettingsDialog.h/cpp`): non-modal band customization with 6 presets and live preview.
- **`GlobalSettingsDialog`** (`src/gui/GlobalSettingsDialog.h/cpp`): *General*, *Audio & Microphones*, and *Keyboard Shortcuts* tabs.
- **`ExportDialog`** (`src/gui/ExportDialog.h/cpp`): Basic and Expert export modes, mixer, time range.
- **`ClickableSlider`** (`src/gui/ClickableSlider.h`): header-only `QSlider` subclass supporting click-to-seek.

---

## Utils Layer

### `TimeFormatter` (`src/utils/TimeFormatter.h/cpp`)
- `format(qint64 ms)` → `"MM:SS"` or `"HH:MM:SS"`
- `formatWithMillis(qint64 ms)` → `"MM:SS.mmm"`
- `formatSMPTE(qint64 ms, double fps = 25.0)` → `"HH:MM:SS:FF"`

---

## Data Flow & Signals/Slots Wiring

### Playback Sync
```
PlaybackEngine::positionChanged(ms)
    ├──→ RythmoOverlay::sync(ms) → RythmoWidget::sync(ms)
    ├──→ MainWindow::syncTrackPlayers() → TrackPlayer
    ├──→ MainWindow: updates time label (standard or SMPTE)
    └──→ TakeTimeline: moves playhead
```

### Recording & Comping
```
MainWindow::toggleRecording()
    ├──→ [optional countdown] → [optional pre-roll]
    ├──→ AudioRecorder[i]::startRecording(sessionTakePath)  [armed tracks]
    ├──→ [if fullscreen checked] enterFullscreenRecording()
    └──→ PlaybackEngine::play()

Stop (Space / button)
    ├──→ AudioRecorder[i]::stopRecording()  (async)
    ├──→ checkRecordedTake(i) once WAV is finalized
    └──→ TakeTrack + TrackPlayer + TakeTimeline + QUndoStack updated
```

### Save / Load
```
MainWindow::onSaveProject()
    ├──→ SaveManager::save() (atomic) or saveWithMedia() (async ZIP)
    └──→ SettingsManager::addRecentProject() → rebuildRecentFilesMenu()

MainWindow::onLoadProject()
    ├──→ SaveManager::extractArchive() [if .zip]
    └──→ SaveManager::load(path, data) → restores UI, text, styles, takes & comp
```

---

## Save System (`.dbi` format)

### Binary Layout

```
┌─────────────────────┬──────────┬───────┬──────────────────┬────────────────┬──────────┐
│ Header (15 bytes)   │ Version  │ Flags │ Payload Size     │ XOR-Masked     │ SHA-256  │
│ "DubInstanteFile"   │ (1 byte) │ (1 B) │ (4 B, LE)        │ JSON Payload   │ Checksum │
│                     │  v2      │       │                  │ (N bytes)      │ (32 B)   │
└─────────────────────┴──────────┴───────┴──────────────────┴────────────────┴──────────┘
```

- **Version 2**: stores multiple takes and comp regions per track (older builds reject v2 rather than silently dropping takes; older v1/0.12 files load with their single take).
- **Payload Size**: stored **little-endian**.
- **XOR mask** (`0x5A`): basic obfuscation against manual editing (not encryption).
- **SHA-256 checksum**: computed on the **unmasked** JSON and verified on load.

### `SaveData` Structures

```cpp
struct TrackSaveData {
    QString text;
    RythmoTrackStyle style;
    double charMs = 0.0;        // Time grid (0 = legacy file)
};

struct TrackAudioSaveData {
    QString audioInput;
    float audioGain = 1.0f;
    TakeTrack takes;            // Takes & comp (project-relative paths)
};

struct SaveData {
    QString videoUrl;
    float videoVolume = 1.0f;
    int trackCount = 1;
    int scrollSpeed = 100;
    bool isTextWhite = false;   // Retained for backward compatibility
    int nextTakeId = 1;
    QList<TrackSaveData> tracks;
    QList<TrackAudioSaveData> audioTracks;
};
```

### ZIP Archives
- Bundles `.dbi` + video + all WAV takes (video stored without recompression).
- Uses `zip -r` (Unix) or PowerShell `Compress-Archive` (Windows) in a background thread (`QtConcurrent::run`) with a free-space pre-check on the destination volume.
- Reopened seamlessly via `SaveManager::extractArchive()` (`unzip` or `tar` on Windows).

---

## Export Pipeline & External Dependencies

The project uses **no external C++ libraries** beyond Qt 6. Runtime tools invoked externally:

| Tool | Used by | Required? |
|------|---------|-----------|
| `ffmpeg` / `ffprobe` | `ExportService`, `ExportDialog`, `FFmpegFrameExtractor` | For export (bundled in official packages) |
| `zip` / `unzip` | `SaveManager` | For `.zip` archives (Unix only) |
| `powershell` / `tar` | `SaveManager` | For `.zip` archives (Windows only) |

---

## Coding Conventions

1. **Strict layer separation**: Core classes never `#include` GUI headers.
2. **GUI = passive rendering**: widgets receive data via slots and emit signals for user actions.
3. **MainWindow = wiring only**: business logic belongs in Core.
4. **Forward declarations** in headers, `#include` in `.cpp` files.
5. **Doxygen comments** on public methods.
6. **Qt naming**: `m_` prefix for member variables, camelCase methods.
7. **CMakeLists.txt**: sources grouped by layer (`CORE_SOURCES`, `GUI_SOURCES`, `UTILS_SOURCES`).

---

## Roadmap

- **v0.4.0 — Project Management** ✅: `.dbi` format, cross-platform ZIP archives.
- **v0.5.0 — Fullscreen Recording & Shortcuts** ✅: fullscreen mode, shortcuts popup.
- **v0.6.0 — Native Android Port** ✅: Kotlin/Jetpack Compose UI + JNI bridge.
- **v0.9.0 — Customization** ✅: per-track styles, 6 presets, live preview.
- **v0.10.0 — Dynamic Multi-Band** ✅: up to 4 rythmo bands and N-channel export mixing.
- **v0.11.0 / v0.11.1 — UI & Arch Linux Build** ✅: UI overhaul, `debian` and `arch` AppImages.
- **v0.12.0 — Stability & Time Grid** ✅: `char_ms`, atomic saves, reopenable archives, full autosave, bundled FFmpeg.
- **In progress — v1.0.0** 🎯: multiple takes & comping, pre-roll, Undo/Redo, configurable shortcuts, multilingual UI + RTL Arabic, SMPTE timecode, anti-domino editing, recent files, Android & iPadOS tablet companion apps.
