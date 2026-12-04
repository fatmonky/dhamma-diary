import UIKit
import UserNotifications

/// Receives taps on mind check-in notifications (spec 9.2) and the diary reminder (spec 11.2).
final class AppDelegate: NSObject, UIApplicationDelegate, UNUserNotificationCenterDelegate {
    func application(
        _ application: UIApplication,
        didFinishLaunchingWithOptions launchOptions: [UIApplication.LaunchOptionsKey: Any]? = nil
    ) -> Bool {
        UNUserNotificationCenter.current().delegate = self
        return true
    }

    func userNotificationCenter(
        _ center: UNUserNotificationCenter,
        didReceive response: UNNotificationResponse
    ) async {
        let identifier = response.notification.request.identifier
        if identifier == DiaryReminder.identifier {
            await MainActor.run {
                MindCheckRouter.shared.tonightRequested = true
            }
            return
        }
        guard identifier.hasPrefix(MindCheckNotifications.identifierPrefix) else { return }
        await MainActor.run {
            MindCheckRouter.shared.openRequested = true
        }
    }

    /// Shown as a banner even when the app is open.
    func userNotificationCenter(
        _ center: UNUserNotificationCenter,
        willPresent notification: UNNotification
    ) async -> UNNotificationPresentationOptions {
        [.banner, .list, .sound]
    }
}
