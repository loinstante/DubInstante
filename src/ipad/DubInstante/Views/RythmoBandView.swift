import SwiftUI
import UIKit
import CoreText

private extension RythmoStyle {
    var uiFont: UIFont {
        switch fontFamilyType {
        case .monospace:
            return UIFont.monospacedSystemFont(ofSize: textSize, weight: .bold)
        case .sansSerif:
            return UIFont.systemFont(ofSize: textSize, weight: .bold)
        case .serif:
            let base = UIFont.systemFont(ofSize: textSize, weight: .bold)
            guard let descriptor = base.fontDescriptor.withDesign(.serif) else { return base }
            return UIFont(descriptor: descriptor, size: textSize)
        }
    }
}

/// Per-character x offsets of the script (kerning included), measured once per
/// text/style so the band can lay out only the characters on screen.
private final class RythmoMetrics {
    private var measuredText: String?
    private var measuredFamily: FontFamilyType?
    private var measuredSize: CGFloat = 0

    private(set) var characters: [Character] = []
    private(set) var offsets: [CGFloat] = [0]

    func update(text: String, style: RythmoStyle) {
        guard text != measuredText
            || style.fontFamilyType != measuredFamily
            || style.textSize != measuredSize else { return }
        measuredText = text
        measuredFamily = style.fontFamilyType
        measuredSize = style.textSize

        characters = Array(text)
        let line = CTLineCreateWithAttributedString(
            NSAttributedString(string: text, attributes: [.font: style.uiFont])
        )
        var result: [CGFloat] = [0]
        result.reserveCapacity(characters.count + 1)
        var utf16Index = 0
        for character in characters {
            utf16Index += String(character).utf16.count
            result.append(CTLineGetOffsetForStringIndex(line, utf16Index, nil))
        }
        offsets = result
    }

    /// Largest index `i` with `offsets[i] <= x`, or 0.
    func index(atOrBefore x: CGFloat) -> Int {
        var low = 0
        var high = offsets.count - 1
        while low < high {
            let mid = (low + high + 1) / 2
            if offsets[mid] <= x {
                low = mid
            } else {
                high = mid - 1
            }
        }
        return low
    }
}

public struct RythmoBandView: View {
    @Binding public var text: String
    @ObservedObject public var clock: PlaybackClock
    public let isPlaying: Bool
    public let speedPixelsPerSecond: Double
    public let style: RythmoStyle
    public let onScrub: (Int64) -> Void
    public let onScrubEnd: () -> Void

    @State private var dragStartMs: Int64 = 0
    @State private var isDragging: Bool = false
    @State private var isEditingText: Bool = false
    @State private var editedText: String = ""
    @State private var metrics = RythmoMetrics()

    public init(
        text: Binding<String>,
        clock: PlaybackClock,
        isPlaying: Bool,
        speedPixelsPerSecond: Double,
        style: RythmoStyle = RythmoPresets.dark,
        onScrub: @escaping (Int64) -> Void,
        onScrubEnd: @escaping () -> Void
    ) {
        self._text = text
        self.clock = clock
        self.isPlaying = isPlaying
        self.speedPixelsPerSecond = speedPixelsPerSecond
        self.style = style
        self.onScrub = onScrub
        self.onScrubEnd = onScrubEnd
    }

    public var body: some View {
        metrics.update(text: text, style: style)

        return ZStack {
            style.backgroundColor

            // TimelineView ticks at the display's refresh rate while playing, and
            // the position is read from the player at each tick.
            TimelineView(.animation(minimumInterval: nil, paused: !isPlaying)) { _ in
                scrollingText(positionMs: clock.liveMs)
            }

            Rectangle()
                .fill(style.playheadColor)
                .frame(width: 4)
                .overlay(
                    VStack(spacing: 0) {
                        Image(systemName: "arrowtriangle.down.fill")
                            .resizable()
                            .scaledToFit()
                            .frame(width: 12, height: 10)
                            .foregroundColor(style.playheadColor)
                        Spacer()
                        Image(systemName: "arrowtriangle.up.fill")
                            .resizable()
                            .scaledToFit()
                            .frame(width: 12, height: 10)
                            .foregroundColor(style.playheadColor)
                    }
                )

            Color.clear
                .contentShape(Rectangle())
                .gesture(dragGesture)
                .onTapGesture(count: 2) {
                    editedText = text
                    isEditingText = true
                }
        }
        .clipShape(RoundedRectangle(cornerRadius: 10))
        .overlay(
            RoundedRectangle(cornerRadius: 10)
                .stroke(Theme.border, lineWidth: 1)
        )
        .alert("Modifier le texte rythmo", isPresented: $isEditingText) {
            TextField("Texte rythmo", text: $editedText)
            Button("Annuler", role: .cancel) {}
            Button("Enregistrer") {
                text = editedText
            }
        }
    }

    private func scrollingText(positionMs: Int64) -> some View {
        let metrics = self.metrics
        let speed = speedPixelsPerSecond
        let style = self.style
        let font = Font(style.uiFont as CTFont)

        return Canvas { context, size in
            let startX: CGFloat = size.width / 2.0 - CGFloat(Double(positionMs) * (speed / 1000.0))
            let pad: CGFloat = style.textSize * 2
            let first = metrics.index(atOrBefore: -startX - pad)
            let last = min(metrics.characters.count, metrics.index(atOrBefore: size.width - startX + pad) + 1)
            guard first < last else { return }

            let visible = Text(String(metrics.characters[first..<last]))
                .font(font)
                .foregroundColor(style.textColor)
            context.draw(
                context.resolve(visible),
                at: CGPoint(x: startX + metrics.offsets[first], y: size.height / 2.0),
                anchor: .leading
            )
        }
    }

    private var dragGesture: some Gesture {
        DragGesture(minimumDistance: 0)
            .onChanged { value in
                // Below 3 pt it is a tap (double-tap edits the text): do not seek.
                guard isDragging || abs(value.translation.width) > 3 else { return }
                if !isDragging {
                    isDragging = true
                    dragStartMs = clock.liveMs
                }
                // Drag left moves forward, drag right moves backward
                let deltaMs = Int64(-value.translation.width / (speedPixelsPerSecond / 1000.0))
                onScrub(max(0, dragStartMs + deltaMs))
            }
            .onEnded { _ in
                if isDragging {
                    isDragging = false
                    onScrubEnd()
                }
            }
    }
}
