import Observation

/// Carries "a notification was tapped" from the app delegate to ContentView:
/// a check-in opens Today, the diary reminder opens Diary › Tonight.
@Observable
@MainActor
final class MindCheckRouter {
    static let shared = MindCheckRouter()

    /// Set when a notification is tapped; ContentView clears it.
    var openRequested = false
    /// Set when the diary reminder is tapped (spec 11.2); ContentView clears it.
    var tonightRequested = false
}
