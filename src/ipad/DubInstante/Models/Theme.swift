import SwiftUI

extension Color {
    init(hex: UInt32) {
        self.init(
            red: Double((hex >> 16) & 0xFF) / 255.0,
            green: Double((hex >> 8) & 0xFF) / 255.0,
            blue: Double(hex & 0xFF) / 255.0
        )
    }
}

// Tokens mirrored by hand from resources/style_dark.qss (desktop).
public enum Theme {
    public static let accent = Color(hex: 0xB65A5F)
    public static let background = Color(hex: 0x1B1B1B)
    public static let surface = Color(hex: 0x242424)
    public static let surfaceRaised = Color(hex: 0x2D2D2D)
    public static let border = Color(hex: 0x2F2F2F)
    public static let borderStrong = Color(hex: 0x434343)
    public static let textPrimary = Color(hex: 0xE8E6E1)
    public static let textSecondary = Color(hex: 0xB3B1AC)
    public static let textMuted = Color(hex: 0x979590)
    public static let danger = Color(hex: 0xFF6A4D)
    public static let success = Color(hex: 0x12C582)
    public static let warning = Color(hex: 0xF3A400)
}
