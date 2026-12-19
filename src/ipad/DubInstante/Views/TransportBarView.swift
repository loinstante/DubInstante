import SwiftUI

public struct TransportBarView: View {
    @ObservedObject public var clock: PlaybackClock
    public let isPlaying: Bool
    public let totalDurationMs: Int64
    public let hasVideo: Bool
    public let isRecording: Bool

    public let onJumpStart: () -> Void
    public let onStepBack5s: () -> Void
    public let onTogglePlayPause: () -> Void
    public let onStepForward5s: () -> Void
    public let onScrub: (Int64) -> Void
    public let onScrubEnd: () -> Void

    public init(
        clock: PlaybackClock,
        isPlaying: Bool,
        totalDurationMs: Int64,
        hasVideo: Bool,
        isRecording: Bool,
        onJumpStart: @escaping () -> Void,
        onStepBack5s: @escaping () -> Void,
        onTogglePlayPause: @escaping () -> Void,
        onStepForward5s: @escaping () -> Void,
        onScrub: @escaping (Int64) -> Void,
        onScrubEnd: @escaping () -> Void
    ) {
        self.clock = clock
        self.isPlaying = isPlaying
        self.totalDurationMs = totalDurationMs
        self.hasVideo = hasVideo
        self.isRecording = isRecording
        self.onJumpStart = onJumpStart
        self.onStepBack5s = onStepBack5s
        self.onTogglePlayPause = onTogglePlayPause
        self.onStepForward5s = onStepForward5s
        self.onScrub = onScrub
        self.onScrubEnd = onScrubEnd
    }

    public var body: some View {
        HStack(spacing: 12) {
            Button(action: onJumpStart) {
                Image(systemName: "backward.end.fill")
                    .font(.system(size: 16))
            }
            .disabled(!hasVideo || isRecording)

            Button(action: onStepBack5s) {
                Image(systemName: "gobackward.5")
                    .font(.system(size: 18))
            }
            .disabled(!hasVideo || isRecording)

            Button(action: onTogglePlayPause) {
                Image(systemName: isPlaying ? "pause.fill" : "play.fill")
                    .font(.system(size: 20))
                    .frame(width: 44, height: 44)
                    .background(Theme.accent)
                    .foregroundColor(.white)
                    .clipShape(Circle())
            }
            .disabled(!hasVideo || isRecording)

            Button(action: onStepForward5s) {
                Image(systemName: "goforward.5")
                    .font(.system(size: 18))
            }
            .disabled(!hasVideo || isRecording)

            Text("\(formatTimecode(clock.positionMs)) / \(formatTimecode(totalDurationMs))")
                .font(.system(size: 13, weight: .semibold, design: .monospaced))
                .foregroundColor(Theme.textPrimary)
                .frame(minWidth: 125, alignment: .leading)

            Slider(
                value: Binding(
                    get: {
                        guard totalDurationMs > 0 else { return 0.0 }
                        return Double(clock.positionMs) / Double(totalDurationMs)
                    },
                    set: { ratio in
                        guard totalDurationMs > 0 else { return }
                        onScrub(Int64(ratio * Double(totalDurationMs)))
                    }
                ),
                in: 0.0...1.0,
                onEditingChanged: { isEditing in
                    if !isEditing { onScrubEnd() }
                }
            )
            .disabled(!hasVideo || isRecording)
        }
        .tint(Theme.accent)
        .foregroundColor(Theme.textSecondary)
        .padding(.horizontal, 16)
        .frame(height: 60)
        .background(Theme.surface)
        .clipShape(RoundedRectangle(cornerRadius: 10))
        .overlay(
            RoundedRectangle(cornerRadius: 10)
                .stroke(Theme.border, lineWidth: 1)
        )
    }

    private func formatTimecode(_ ms: Int64) -> String {
        let totalSeconds = max(0, ms / 1000)
        let minutes = totalSeconds / 60
        let seconds = totalSeconds % 60
        let centis = (max(0, ms) % 1000) / 10
        return String(format: "%02d:%02d.%02d", minutes, seconds, centis)
    }
}
