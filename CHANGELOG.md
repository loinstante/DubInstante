# Changelog

All notable changes to **DubInstante** will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.13.0] - 2026-12-19

### Added
- **GPU Video Rendering (OpenGL)**: `VideoWidget` replaces the software `QPainter` path with OpenGL texture rendering (HiDPI aware, safe fullscreen reparenting, direct RGBA/BGRA upload without `QImage` conversion).
- **Anti-domino Rythmo Editing Mode**: Typing overwrites adjacent spaces and deletions preserve downstream alignment (*Rythmo Band → Anti-domino editing mode*, enabled by default).
- **SMPTE Timecode (`HH:MM:SS:FF`)**: Optional timecode display synced to the video frame rate, with unified time formatting via `TimeFormatter`.
- **Recent Files Menu**: *File → Recent files* submenu listing up to 10 deduplicated projects with a clear action and instant close on mouseout.
- **Companion Tablet Apps (Beta)**: Overhauled Android tablet studio console (`src/tablet/`, Kotlin/Compose 2.0, animated splash, keyboard-safe rythmo band) and new native Swift/SwiftUI iPadOS app (`src/ipad/`, CI built on `macos-26`).
- **Multiple Takes per Track**: Recording no longer replaces the previous take. Every take is kept, and a new take is heard over its own range only (punch-in).
- **Comping**: A take timeline under the video shows each track's takes. Unfold a track and click a take to hear it in that region; add a comp cut at the playhead with `S` (configurable) or with a right-click, remove cuts and takes from the context menu.
- **Pre-roll**: Playback starts a configurable number of seconds (default 2) before the punch-in point; the armed track keeps playing its previous take until then.
- **Undo / Redo** (`Ctrl+Z` / `Ctrl+Shift+Z`, Edit menu): typing on a band (merged until a pause), recordings, comp edits and adding or removing a band. Undoing a recording brings the previous take back.
- **Shortcuts**: Open project (`Ctrl+O`), open video (`Ctrl+Shift+O`), export (`Ctrl+E`), go to start (`Home`) and window fullscreen (`F11`), all configurable. A new default never takes a key the user already assigned.
- **Languages**: The interface follows the system language, or the one picked in the global settings. Available in English, French, Spanish, Brazilian Portuguese, German, Italian, Japanese, Simplified Chinese, Russian and Arabic (right-to-left); other languages fall back to English. Spanish to Arabic are machine translations awaiting review by native speakers.

### Changed
- **Audio Output Profiles**: Stabilized with duplicate prevention, orphaned active-profile cleanup, hot-plug detection (`QMediaDevices::audioOutputsChanged`), `[disconnected]` indicator, automatic fallback to system default, and direct access to the *Audio & Microphones* tab via *Audio → Manage outputs...*.
- **Documentation**: Updated FR and EN user guides and architecture reference in parity (`docs/fr/README.md` and `docs/en/README.md`).
- **Stop Recording with Space**: `Space` now ends the take (default was `Escape`, which the rythmo band uses to push text); `Escape` still leaves the fullscreen recording.
- **Interface Language**: Source texts are now English and the French interface comes from its translation; menus and buttons that mixed French and English ("Files", "Open MP4", "PLAY", "Master Vol") are consistent in each language.
- **Project Format**: `.dbi` files are now version 2 (takes and comp per track). Projects from 0.12 and earlier open with their take as the only one; older builds refuse version 2 files instead of losing takes.
- **Timeline**: The take timeline replaces the thin seek bar under the video; the splitter between them is resizable.
- **Export**: The mix follows the comp exactly, with every take trimmed to its region. The filter graph is passed to ffmpeg through a file, so heavily comped projects stay under the Windows command-line limit.

### Fixed
- **Busy Recording**: Opening a video or project and exporting are disabled while a take is being recorded.
- **Pause During a Take**: Play/pause (button or shortcut) during a recording used to pause the video while the microphone kept recording, putting the take out of sync. It now stops the recording.

## [0.12.0] - 2026-07-04

### Fixed
- **Export Time Range**: "Tout le projet" and "Dernier enregistrement" were inverted, truncating full exports to the last take's duration.
- **Export Mix Volumes**: `amix` no longer attenuates each track by the number of inputs (`normalize=0`); user-set volumes are now respected.
- **Export with Idle Tracks**: A track without any recorded take no longer blocks the export.
- **Partial Export Cleanup**: Failed or cancelled exports now delete the incomplete output file, and a Cancel button is available during export.
- **Project Save Integrity**: `.dbi` saves are now atomic — a disk-full or crash mid-write can no longer destroy the previous save. Corrupted or oversized files are rejected on load.
- **Font Persistence**: Per-track font family and weight are now saved and restored (older files fall back to the Classic style).
- **Preview After Recording**: Previews reload only once the recorded WAV is finalized, fixing intermittent silent previews right after stopping.
- **Frame Extractor Stability**: The FFmpeg worker is now thread-safe, survives audio-only or corrupted files, and reports errors through a dialog instead of crashing.
- **Audio Output Profiles**: Profiles whose device name contains parentheses (common on Windows) are no longer corrupted on save.
- **Large Project Archives**: ZIP archiving now uses the destination volume for temporary files (instead of a RAM-backed tmpfs), pre-checks free space, and stores video without recompression.
- **Autosave Completeness**: Autosave now serializes recording metadata (takes, durations, paths), matching manual saves.

- **Export Punch-in**: Takes are placed at their recording position in the exported file (`adelay`/`atrim` in the filter graph); "Dernier enregistrement" exports the matching video excerpt instead of the first seconds of the film.
- **Rythmo Sync Accuracy**: The band draws one character per cell of its time grid. The text used to slide away from the grid by up to ~120 ms, depending on window width.
- **Rythmo Sync Portability**: Each track stores its time grid (`char_ms`) in the project. Changing the font size, or opening the project on a machine with other font metrics, no longer moves the sync; older projects load as before.
- **Long Typing Sessions**: Cursor steps follow the time grid exactly instead of adding a rounded duration per key, which ended up swapping characters after ~160 keystrokes at some speeds.
- **Preview After Loading a Project**: Loading a project over another one reloads the take previews (the previous project's take kept playing).
- **Project Paths**: Paths read from a project file are confined to the project folder; absolute take paths are only accepted from the autosave.
- **Recording Guards**: Recording is refused without an armed track or a microphone, and empty takes are reported. Recording or loading a project is refused while an export is reading the takes.

### Added
- **Reopenable Archives**: `.zip` project archives can be loaded back (video and takes included).
- **Unsaved Changes**: Modified projects are marked in the title bar and prompt before closing, loading or opening a video; "Save" writes to the current project file.
- **Autosave Recovery**: An autosave left by a crash is offered for restoration at startup.
- **Bundled FFmpeg**: `ffmpeg` and `ffprobe` ship in every package; a missing tool is reported before the export dialog opens.

### Changed
- **Shortcuts**: `Ctrl+S` saves the project (`Ctrl+Shift+S`: save as); stopping a recording moves to `Esc`.
- **Rythmo Fonts**: The font selector only lists fixed-pitch fonts.
- **Unified Version**: The application version now comes from CMake (`0.12.0`) — release candidate for human testing before v1.0.0.
## [0.11.1] - 2026-07-13

### Fixed
- **Arch Linux Crash (#7)**: Fixed the segmentation fault with `GStreamer-CRITICAL` errors on Arch-based distros (Arch, EndeavourOS, Manjaro) by splitting the Linux release into two AppImages. The new `DubInstante_arch_<version>.AppImage` is built on Arch Linux against current system libraries and uses the Qt Multimedia FFmpeg backend (no GStreamer bundled).

### Changed
- **Linux Artifact Rename**: The Ubuntu-built AppImage is now named `DubInstante_debian_<version>.AppImage` (previously `DubInstante_linux_<version>.AppImage`). Update any scripts downloading by the old name.

## [0.11.0] - 2026-03-31

### Fixed
- **Fullscreen Recording Alignment**: Fixed a bug where the Rythmo bands stayed stuck in the middle of the screen when entering fullscreen recording. They now correctly automatically stick to the bottom.
- **Track Separation Consistency**: Fixed the visual styling of tracks 3 and 4 so they are properly separated with consistent spacing and headers natively like tracks 1 and 2, instead of being joined together.

## [0.10.0] - 2026-03-19

### Added
- **Dynamic Multi-Band Support**: Replaced the hard-coded 2-track system with dynamic support for up to 4 simultaneous Rythmo bands.
- **Track Selection UI**: Replaced the "Activer 2e piste" toggle with a dynamic `[ - ] N bande(s) rythmo [ + ]` counter inside the "Bande Rythmo" menu.

### Changed
- **Save Architecture Core**: Dropped outdated save format backward compatibility to replace hardcoded track fields with dynamic arrays representing N tracks' metadata and styles.
- **N-Channel Audio Export**: Vastly enhanced the FFmpeg `amix` command in `ExportService` to dynamically iterate through and merge N active audio channels alongside the main video track.
- **Settings Delegation**: `TrackSettingsDialog` and `RythmoOverlay` dynamically render and style up to 4 elements instantly.

## [0.9.0] - 2026-03-04

### Added
- **Advanced Rythmo Band Customization**: Per-track styling system for the Rythmo band with independent font, text color, background color, and global size controls.
- **Track Style Presets**: 6 built-in presets (Classic, Dark, Blue, Red, Green, Yellow) for quick visual customization.
- **Track Settings Dialog**: New non-modal dialog (`TrackSettingsDialog`) accessible from the "Personalize Rythmo" menu with live preview, toggle track selector, font combo box, color pickers, and size control.
- **Per-Track Font Selection**: `QFontComboBox` with scalable font filter for reliable cross-platform font selection.
- **Live Preview**: Real-time animated preview widget in the settings dialog shows style changes instantly.

### Changed
- **RythmoManager**: Extended `RythmoTrackData` with `RythmoTrackStyle` struct. Font metrics (`charWidth`, `cursorIndex`, `charDurationMs`) are now calculated per-track based on the track's individual style.
- **RythmoWidget**: Rendering now uses `RythmoTrackStyle` for font, text color, and background color instead of hardcoded values.
- **SaveManager**: `SaveData.tracks` upgraded from `QStringList` to `QList<TrackSaveData>` to persist both text and style information per track.

### Technical
- **Backward Compatibility**: Old `.dbi` files (v0.8 and earlier) load correctly with a default "Classic" style applied to all tracks — no crashes.
- **Zero Regression**: Existing `QVector`-based dynamic track system preserved. No hardcoding of track indices.
- **Architecture Compliance**: Core layer (`RythmoTrackStyle`) uses only `QColor`/`QFont` — no `QWidget` dependencies. All UI logic remains in the GUI layer.

## [0.6.0] - 2026-02-25

### Added
- **Native Android App**: Transitioned from QML prototype to a high-performance native Android application (Kotlin/Jetpack Compose).
- **JNI Integration**: Integrated the core C++ engine via Java Native Interface (JNI) for high-precision Rythmo synchronization.
- **Enhanced Mobile UI**: Streamlined interface with compact header, integrated video player, and optimized Rythmo band for mobile screens.
- **Audio & Export**: Native microphone capture and FFmpeg-powered video/audio mixing for Android.
- **CI/CD Build**: Automated APK builds for the native app on GitHub Actions.
- **Mobile Feedback**: Added quick-report links for mobile users to report bugs easily.

## [0.5.0] - 2026-02-16

### Added
- **Fullscreen Recording Mode**: New "Fullscreen Recording" checkbox — when enabled, the video player and rythmo band go fullscreen during recording for an immersive experience.
- **Stop Recording Shortcut**: `Ctrl+S` immediately stops the active recording session.
- **Shortcuts Popup Menu**: New "⌨" button in the control bar displays all available keyboard shortcuts.

### Fixed
- **edition of the rythmo band**: fixed the rythmo band that could be changed when recording 

## [0.4.2] - 2026-02-13

### Fixed
- **macOS Launch**: Simplified installation with `xattr -c` as the primary Gatekeeper workaround (confirmed working).
- **macOS CI Test**: Added dedicated smoke-test workflow (`test-macos.yml`) with headless launch verification.
- **macOS CI Compatibility**: Fixed `timeout` command not available on macOS runners (replaced with `perl` alarm).

## [0.4.1] - 2026-02-13

### Fixed
- **macOS "App is Damaged"**: Added ad-hoc code signing (`codesign --force --deep --sign -`) in CI to prevent Gatekeeper from flagging the app as damaged.
- **macOS Build**: Repaired bundle generation and deployment. The app is now correctly packaged as a `.app` bundle inside a `.dmg`.
- **macOS CI Pipeline**: Split packaging into 3 steps (macdeployqt → codesign → hdiutil) for reliability.
- **macOS Gatekeeper Docs**: Added `xattr -cr` Terminal workaround for first-launch issues.

## [0.4.0] - 2026-02-11

### Added
- **Project Management System**: New `.dbi` custom binary format with XOR obfuscation and SHA-256 integrity checks.
- **ZIP Archives**: Capability to bundle the project file and video into a single portable `.zip` archive.
- **Async Saving**: Non-blocking save operations with progress indicators for large video archives.
- **Cross-Platform Compression**: Native support for PowerShell (Windows) and `zip` (Unix) for project bundling.
- **Technical Documentation**: Comprehensive onboarding guides in English and French covering the entire architecture.

## [0.3.5] - 2026-02-11

### Added
- **Macos standalone build**: Added standalone build for macos

### Fixed
- **GitHub Actions**: unifying all platform build process


## [0.3.4] - 2026-02-09

### Added
- **Ultra-Smooth 60FPS Rythmo**: Implemented dedicated interpolation loop for decoupled, high-framerate band scrolling.
- **Precision Snap-to-Grid**: Smart nearest-neighbor character alignment when paused for intuitive editing.
- **Unified Cursors**: Perfectly aligned the timestamp line and the playback guide line for zero-parallax editing.

### Fixed
- **Rythmo Navigation**: Backspace now allows moving back through empty space beyond the end of text.
- **Stability**: Fixed a segmentation fault on startup related to uninitialized timers.
- **Video Engine**: Refined media loading sequence (PlaybackEngine) to ensure consistent frame rendering on file open.

## [0.3.3] - 2026-02-09

### Technical
- **Refactoring**: refactoring entire Main class with seperation of Core and UI preparing future platform availability 

## [0.3.2] - 2026-01-27

### Added
- **Track 2 audio recording not mendatory**: add possibility to record with only one mic but with the 
 rythmo band of the second track
### Fixed
- **Export**: Fixed export errors by ensuring proper file paths and permissions
- **Export**: Fixed export errors by ensuring proper audio recording and export

### Technical
- **refactoring mainwindows class**: fixing the mainclass that was godclass for better security, maintainability and bug preventing 

## [0.3.1] - 2026-01-24

### Fixed
- **Windows Build**: Fixed build errors on Windows using github actions

## [0.3.0] - 2026-01-24

### Added
- **Rythmo Text Color Toggle**: Switch between Black and White text for better visibility on different video backgrounds
- **Virtualized Rythmo Rendering**: Drastically improved performance by only rendering the visible portion of the text band.
- **Instant Editing Feedback**: Decoupled text input and scrolling from video engine latency, ensuring smooth typing even on massive (50GB+) files.
- **Professional Seek Debouncing**: Implemented smart batching of video seek requests during rapid editing or scrubbing to prevent disk I/O saturation.

### Fixed
- **Large File Lag**: Resolved significant performance drops and UI freezing when working with 50min+ videos.
- **Missing Icons**: Resolved "Cannot open file" errors for `volume_up.svg` and `fiber_manual_record.svg` by mapping them to existing assets

### Technical
- **Font Metric Caching**: Implemented caching for fixed-font character widths to reduce CPU overhead during text rendering.
- **Optimized Paint Pipeline**: Refined the RythmoWidget refresh cycle for smoother animations and lower power consumption.

## [0.2.0] - 2026-01-21

### Added
- **Project Rebranding**: Officially renamed the software from DUBSync to **DubInstante**

## [0.1.0] - 2026-01-21

### Added
- **Dual Track Recording**: Second independent audio input for simultaneous two-track dubbing
- **Track 2 Controls**: Dedicated microphone selection, gain control, and volume slider for second track
- **Track 2 Toggle**: "Activer Piste 2" checkbox to enable/disable second track recording
- **Dual Rythmo Display**: Second rythmo band overlay for complex dubbing workflows
- **Multi-Track Export**: FFmpeg export now merges both audio tracks with the original video

### Changed
- Refactored audio recording architecture to support multiple `AudioRecorderManager` instances
- Enhanced UI layout with collapsible Track 2 section
- Improved rythmo overlay system with transparent dual-band rendering

### Technical
- Added `AudioRecorderManager2` for second track audio capture
- Implemented `RythmoOverlay` component for dual rythmo display
- Extended `Exporter` to handle multi-track audio merging
- Updated file paths for second track (`temp_dub_2.wav`, `recorded_audio_2.wav`)

---

## [0.0.0] - 2026-01-12

### Initial Release
- **Single Track Recording**: Professional audio dubbing with one microphone input
- **Rythmo Band**: Interactive scrolling text synchronized with video playback
- **Video Playback**: Hardware-accelerated player with frame-by-frame navigation
- **Audio Controls**: Microphone selection, gain adjustment, and volume control
- **Speed Control**: Variable playback speed (1% to 400%) for practice
- **Export Functionality**: FFmpeg-based video/audio merging
- **Modern UI**: Clean, professional interface with Qt 6 styling
- **Keyboard Shortcuts**: Space (play/pause), Esc (insert & play), arrows (frame navigation)

### Features
- OpenGL-accelerated video rendering
- Direct text input on rythmo band
- Real-time audio monitoring
- WAV recording with configurable gain
- Interactive timeline scrubbing
- Cross-platform support (Windows, Linux)

### Core Infrastructure
- **Complete Dubbing Foundation**: Built the entire professional dubbing system from scratch
- **PlayerController Engine**: Full multimedia playback architecture with Qt 6 Multimedia
- **Audio Recording Pipeline**: High-quality WAV capture system with device management
- **Rythmo Synchronization**: Real-time text band synchronized with video timeline
- **Export Pipeline**: FFmpeg integration for video/audio merging
- **OpenGL Rendering**: Hardware-accelerated video display system
- **UI Framework**: Modern, responsive interface with custom Qt styling

---