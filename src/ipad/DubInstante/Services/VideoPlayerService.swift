import Foundation
import AVFoundation
import Combine

public final class VideoPlayerService: ObservableObject {
    public let player: AVPlayer
    public let auditionPlayer: AVPlayer = AVPlayer()
    public let clock: PlaybackClock

    @Published public var isPlaying: Bool = false
    @Published public var totalDurationMs: Int64 = 0
    @Published public var isAuditionPlaying: Bool = false
    @Published public var currentVideoURL: URL?

    private var timeObserverToken: Any?
    private var endObserverToken: NSObjectProtocol?
    private var isAccessingSecurityScoped: Bool = false
    private var isScrubSeekInFlight: Bool = false
    private var pendingScrubMs: Int64?

    public init() {
        let videoPlayer = AVPlayer()
        player = videoPlayer
        clock = PlaybackClock(player: videoPlayer)
        setupTimeObserver()
        setupEndObserver()
    }

    deinit {
        removeTimeObserver()
        if let token = endObserverToken {
            NotificationCenter.default.removeObserver(token)
        }
        if isAccessingSecurityScoped, let url = currentVideoURL {
            url.stopAccessingSecurityScopedResource()
        }
    }

    public func loadVideo(url: URL) {
        if isAccessingSecurityScoped, let prevUrl = currentVideoURL {
            prevUrl.stopAccessingSecurityScopedResource()
            isAccessingSecurityScoped = false
        }

        if url.startAccessingSecurityScopedResource() {
            isAccessingSecurityScoped = true
        }

        currentVideoURL = url
        let asset = AVURLAsset(url: url)
        let playerItem = AVPlayerItem(asset: asset)

        player.replaceCurrentItem(with: playerItem)
        clock.isPlaying = false
        clock.set(0)
        isPlaying = false

        Task { @MainActor in
            do {
                let duration = try await asset.load(.duration)
                let seconds = CMTimeGetSeconds(duration)
                if !seconds.isNaN && seconds > 0 {
                    self.totalDurationMs = Int64(seconds * 1000)
                } else {
                    self.totalDurationMs = 0
                }
            } catch {
                print("Failed to load duration: \(error)")
                self.totalDurationMs = 0
            }
        }
    }

    public func play() {
        player.play()
        if isAuditionPlaying {
            auditionPlayer.play()
        }
        clock.isPlaying = true
        isPlaying = true
    }

    public func pause() {
        player.pause()
        auditionPlayer.pause()
        clock.set(clock.liveMs)
        clock.isPlaying = false
        isPlaying = false
    }

    public func togglePlayPause() {
        if isPlaying {
            pause()
        } else {
            play()
        }
    }

    /// Frame-accurate seek (buttons, end of a drag).
    public func seek(toMs ms: Int64) {
        let clamped = clampedMs(ms)
        clock.set(clamped)
        let cmTime = CMTime(value: clamped, timescale: 1000)

        player.seek(to: cmTime, toleranceBefore: .zero, toleranceAfter: .zero)
        if isAuditionPlaying {
            auditionPlayer.seek(to: cmTime, toleranceBefore: .zero, toleranceAfter: .zero)
        }
    }

    /// Drag seek: keyframe-tolerant, and one seek at a time (the latest target wins).
    public func scrub(toMs ms: Int64) {
        let clamped = clampedMs(ms)
        clock.set(clamped)
        if isScrubSeekInFlight {
            pendingScrubMs = clamped
        } else {
            issueScrubSeek(clamped)
        }
    }

    public func endScrub() {
        pendingScrubMs = nil
        seek(toMs: clock.positionMs)
    }

    public func stepSeconds(_ delta: Double) {
        let currentSec = Double(clock.liveMs) / 1000.0
        let targetSec = max(0, min(currentSec + delta, Double(totalDurationMs) / 1000.0))
        seek(toMs: Int64(targetSec * 1000))
    }

    public func setVolume(_ volume: Float) {
        player.volume = max(0.0, min(volume, 1.0))
    }

    public func setAuditionVolume(_ volume: Float) {
        auditionPlayer.volume = max(0.0, min(volume, 1.0))
    }

    public func startAudition(with takeURL: URL) {
        let takeItem = AVPlayerItem(url: takeURL)
        auditionPlayer.replaceCurrentItem(with: takeItem)

        // Reset both to beginning for auditioning
        seek(toMs: 0)
        isAuditionPlaying = true
        play()
    }

    public func stopAudition() {
        auditionPlayer.pause()
        isAuditionPlaying = false
    }

    public func toggleAudition(with takeURL: URL) {
        if isAuditionPlaying {
            stopAudition()
            pause()
        } else {
            startAudition(with: takeURL)
        }
    }

    private func clampedMs(_ ms: Int64) -> Int64 {
        max(0, min(ms, totalDurationMs > 0 ? totalDurationMs : ms))
    }

    private func issueScrubSeek(_ ms: Int64) {
        isScrubSeekInFlight = true
        let cmTime = CMTime(value: ms, timescale: 1000)
        player.seek(to: cmTime, toleranceBefore: .positiveInfinity, toleranceAfter: .positiveInfinity) { [weak self] _ in
            DispatchQueue.main.async {
                guard let self = self else { return }
                self.isScrubSeekInFlight = false
                if let next = self.pendingScrubMs {
                    self.pendingScrubMs = nil
                    self.issueScrubSeek(next)
                }
            }
        }
        if isAuditionPlaying {
            auditionPlayer.seek(to: cmTime, toleranceBefore: .positiveInfinity, toleranceAfter: .positiveInfinity)
        }
    }

    private func setupTimeObserver() {
        // The rythmo band reads the clock per display frame; this only feeds the timecode and slider.
        let interval = CMTime(value: 1, timescale: 30)
        timeObserverToken = player.addPeriodicTimeObserver(forInterval: interval, queue: .main) { [weak self] time in
            guard let self = self, self.isPlaying else { return }
            let ms = Int64(CMTimeGetSeconds(time) * 1000)
            if ms >= 0 {
                self.clock.set(ms)
            }
        }
    }

    private func setupEndObserver() {
        endObserverToken = NotificationCenter.default.addObserver(
            forName: .AVPlayerItemDidPlayToEndTime,
            object: nil,
            queue: .main
        ) { [weak self] note in
            guard let self = self,
                  (note.object as? AVPlayerItem) === self.player.currentItem else { return }
            self.pause()
            if self.isAuditionPlaying {
                self.stopAudition()
            }
        }
    }

    private func removeTimeObserver() {
        if let token = timeObserverToken {
            player.removeTimeObserver(token)
            timeObserverToken = nil
        }
    }
}
