import SwiftUI

@main
struct DubInstanteApp: App {
    var body: some Scene {
        WindowGroup {
            MainStudioView()
                .preferredColorScheme(.dark)
                .tint(Theme.accent)
        }
    }
}
