import AVFoundation
import Combine

/// Playback position, isolated from the rest of the view model so that only the
/// views observing it (rythmo band, transport bar) refresh when it changes.
public final class PlaybackClock: ObservableObject {
    @Published public private(set) var positionMs: Int64 = 0
    public var isPlaying: Bool = false

    private let player: AVPlayer

    public init(player: AVPlayer) {
        self.player = player
    }

    /// Reads the player directly while playing, so a per-frame caller is not
    /// limited by the observer's publish rate.
    public var liveMs: Int64 {
        guard isPlaying else { return positionMs }
        let seconds = CMTimeGetSeconds(player.currentTime())
        return seconds.isFinite && seconds >= 0 ? Int64(seconds * 1000) : positionMs
    }

    public func set(_ ms: Int64) {
        if ms != positionMs {
            positionMs = ms
        }
    }
}
