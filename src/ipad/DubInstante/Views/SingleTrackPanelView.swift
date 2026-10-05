import SwiftUI

public struct SingleTrackPanelView: View {
    public let isRecording: Bool
    public let onRecordToggle: () -> Void
    public let hasTake: Bool
    public let takeDurationMs: Int64
    public let isAuditionPlaying: Bool
    public let onAuditionToggle: () -> Void
    public let onClearTake: () -> Void

    @Binding public var volume: Float
    @Binding public var micVolume: Float
    @Binding public var rythmoSpeed: Double
    public let hasVideo: Bool

    public init(
        isRecording: Bool,
        onRecordToggle: @escaping () -> Void,
        hasTake: Bool,
        takeDurationMs: Int64,
        isAuditionPlaying: Bool,
        onAuditionToggle: @escaping () -> Void,
        onClearTake: @escaping () -> Void,
        volume: Binding<Float>,
        micVolume: Binding<Float>,
        rythmoSpeed: Binding<Double>,
        hasVideo: Bool
    ) {
        self.isRecording = isRecording
        self.onRecordToggle = onRecordToggle
        self.hasTake = hasTake
        self.takeDurationMs = takeDurationMs
        self.isAuditionPlaying = isAuditionPlaying
        self.onAuditionToggle = onAuditionToggle
        self.onClearTake = onClearTake
        self._volume = volume
        self._micVolume = micVolume
        self._rythmoSpeed = rythmoSpeed
        self.hasVideo = hasVideo
    }

    public var body: some View {
        VStack(spacing: 16) {
            // Header with Status Badge
            HStack {
                VStack(alignment: .leading, spacing: 2) {
                    Text("Piste 1 • Studio Mic")
                        .font(.system(size: 16, weight: .bold))
                        .foregroundColor(Theme.textPrimary)
                    Text("1 Micro • 1 Bande Rythmo")
                        .font(.system(size: 12))
                        .foregroundColor(Theme.textMuted)
                }
                Spacer()

                // Status Badge
                statusBadge
            }

            Divider().background(Theme.border)

            ScrollView(showsIndicators: false) {
                VStack(spacing: 16) {
                    // Big Recording Button
                    recordButtonSection

                    // Take Audition Section
                    if hasTake {
                        takeAuditionCard
                    }

                    // Mixing Volumes Section
                    mixingSection

                    // Rythmo Band Speed Section
                    speedControlSection
                }
            }
        }
        .padding(16)
        .frame(width: 340)
        .background(Theme.surface)
        .clipShape(RoundedRectangle(cornerRadius: 14))
        .overlay(
            RoundedRectangle(cornerRadius: 14)
                .stroke(Theme.border, lineWidth: 1)
        )
    }

    // MARK: - Subviews

    private var statusBadge: some View {
        let (text, color, textColor): (String, Color, Color) = {
            if isRecording { return ("Recording", Theme.danger, Theme.background) }
            if isAuditionPlaying { return ("Audition", Theme.warning, Theme.background) }
            if hasTake { return ("Prise Prête", Theme.success, Theme.background) }
            return ("Veille", Theme.surfaceRaised, Theme.textMuted)
        }()

        return Text(text)
            .font(.system(size: 11, weight: .bold))
            .foregroundColor(textColor)
            .padding(.horizontal, 8)
            .padding(.vertical, 4)
            .background(color)
            .cornerRadius(12)
    }

    private var recordButtonSection: some View {
        Button(action: onRecordToggle) {
            HStack(spacing: 12) {
                Image(systemName: isRecording ? "stop.circle.fill" : "record.circle")
                    .font(.system(size: 24))
                Text(isRecording ? "ARRÊTER L'ENREGISTREMENT" : "ENREGISTRER LA PRISE")
                    .font(.system(size: 13, weight: .bold))
            }
            .frame(maxWidth: .infinity)
            .frame(height: 52)
            .background(isRecording ? Theme.danger : Theme.accent)
            .foregroundColor(Theme.textPrimary)
            .cornerRadius(10)
            .shadow(color: isRecording ? Theme.danger.opacity(0.6) : .clear, radius: 8)
        }
        .disabled(!hasVideo)
    }

    private var takeAuditionCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            HStack {
                Image(systemName: "waveform")
                    .foregroundColor(Theme.success)
                Text("Prise enregistrée (\(String(format: "%.1f", Double(takeDurationMs) / 1000.0))s)")
                    .font(.system(size: 13, weight: .semibold))
                    .foregroundColor(Theme.textPrimary)
                Spacer()
                Button(action: onClearTake) {
                    Image(systemName: "trash")
                        .font(.system(size: 13))
                        .foregroundColor(Theme.danger)
                }
            }

            Button(action: onAuditionToggle) {
                HStack {
                    Image(systemName: isAuditionPlaying ? "pause.fill" : "play.fill")
                    Text(isAuditionPlaying ? "Arrêter l'audition" : "Écouter la prise synchronisée")
                        .font(.system(size: 13, weight: .medium))
                }
                .frame(maxWidth: .infinity)
                .frame(height: 38)
                .background(isAuditionPlaying ? Theme.warning : Theme.surfaceRaised)
                .foregroundColor(Theme.textPrimary)
                .cornerRadius(8)
            }
        }
        .padding(12)
        .background(Theme.surfaceRaised)
        .cornerRadius(10)
        .overlay(
            RoundedRectangle(cornerRadius: 10)
                .stroke(Theme.success.opacity(0.3), lineWidth: 1)
        )
    }

    private var mixingSection: some View {
        VStack(alignment: .leading, spacing: 12) {
            Text("Niveaux & Mixage")
                .font(.system(size: 13, weight: .bold))
                .foregroundColor(Theme.textPrimary)

            // Video Audio Level
            VStack(alignment: .leading, spacing: 4) {
                HStack {
                    Text("Volume Vidéo")
                        .font(.system(size: 12))
                        .foregroundColor(Theme.textMuted)
                    Spacer()
                    Text("\(Int(volume * 100))%")
                        .font(.system(size: 12, weight: .semibold))
                        .foregroundColor(Theme.textPrimary)
                }
                Slider(value: $volume, in: 0.0...1.0)
                    .tint(Theme.accent)
            }

            // Microphone Take Level
            VStack(alignment: .leading, spacing: 4) {
                HStack {
                    Text("Volume Prise Voix")
                        .font(.system(size: 12))
                        .foregroundColor(Theme.textMuted)
                    Spacer()
                    Text("\(Int(micVolume * 100))%")
                        .font(.system(size: 12, weight: .semibold))
                        .foregroundColor(Theme.textPrimary)
                }
                Slider(value: $micVolume, in: 0.0...1.0)
                    .tint(Theme.accent)
            }
        }
        .padding(12)
        .background(Theme.surfaceRaised)
        .cornerRadius(10)
    }

    private var speedControlSection: some View {
        VStack(alignment: .leading, spacing: 6) {
            HStack {
                Text("Vitesse Défilement")
                    .font(.system(size: 12))
                    .foregroundColor(Theme.textMuted)
                Spacer()
                Text("\(Int(rythmoSpeed)) px/s")
                    .font(.system(size: 12, weight: .semibold))
                    .foregroundColor(Theme.textPrimary)
            }

            Slider(value: $rythmoSpeed, in: 40.0...250.0, step: 5.0)
                .tint(Theme.accent)
        }
        .padding(12)
        .background(Theme.surfaceRaised)
        .cornerRadius(10)
    }
}
