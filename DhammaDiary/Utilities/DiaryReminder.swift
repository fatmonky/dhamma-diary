import Foundation
import OSLog
import SwiftData
import UserNotifications

/// When the diary reminder fires (spec 11.1). A pure function, so it can be tested.
enum DiaryReminderSchedule {
    static let dayRange = 2...7
    static let defaultDays = 3
    static let hour = 20

    /// 20:00 on the reflection day `days` after the later of `lastEntryDay` and
    /// `since` (both calendar dates: reflection days), or nil when that time
    /// has passed, so it fires at most once per entry.
    static func fireDate(
        lastEntryDay: Date?,
        since: Date,
        days: Int,
        now: Date,
        calendar: Calendar = .current
    ) -> Date? {
        let n = min(max(days, dayRange.lowerBound), dayRange.upperBound)
        let start = calendar.startOfDay(for: since)
        let base = lastEntryDay.map { max(calendar.startOfDay(for: $0), start) } ?? start
        guard let day = calendar.date(byAdding: .day, value: n, to: base),
              let fire = calendar.date(bySettingHour: hour, minute: 0, second: 0, of: day),
              fire > now
        else { return nil }
        return fire
    }
}

/// The gentle reminder after a few days without a diary entry (spec 11).
/// Local only: one pending notification, scheduled on the phone.
@MainActor
enum DiaryReminder {
    static let identifier = "diaryreminder.next"
    static let enabledKey = "diaryReminder.enabled"
    static let daysKey = "diaryReminder.days"
    static let sinceKey = "diaryReminder.since"

    private static let logger = Logger(subsystem: "com.whitestone.DhammaDiary", category: "diaryreminder")
    private static var defaults: UserDefaults { .standard }
    private static var center: UNUserNotificationCenter { .current() }

    static var isEnabled: Bool { defaults.bool(forKey: enabledKey) }

    /// After how many days without an entry (2–7, three until changed).
    static var days: Int {
        let stored = defaults.integer(forKey: daysKey)
        return DiaryReminderSchedule.dayRange.contains(stored) ? stored : DiaryReminderSchedule.defaultDays
    }

    /// The reflection day the reminder was turned on.
    private static var since: Date {
        defaults.string(forKey: sinceKey).flatMap(DateHelpers.date(from:)) ?? DateHelpers.currentReflectionDay
    }

    static func status() async -> MindCheckNotifications.Status {
        guard isEnabled else { return .off }
        return await isAuthorized() ? .on : .blocked
    }

    /// Turns it on, asking for permission if needed, and schedules it.
    @discardableResult
    static func start(in context: ModelContext) async -> MindCheckNotifications.Status {
        defaults.set(true, forKey: enabledKey)
        defaults.set(DateHelpers.dayKey(for: DateHelpers.currentReflectionDay), forKey: sinceKey)
        do {
            _ = try await center.requestAuthorization(options: [.alert, .sound])
        } catch {
            logger.error("Notification permission request failed: \(error.localizedDescription)")
        }
        await refresh(in: context)
        return await status()
    }

    static func stop() {
        defaults.set(false, forKey: enabledKey)
        center.removePendingNotificationRequests(withIdentifiers: [identifier])
    }

    static func setDays(_ count: Int, in context: ModelContext) async {
        let clamped = min(max(count, DiaryReminderSchedule.dayRange.lowerBound), DiaryReminderSchedule.dayRange.upperBound)
        guard clamped != days else { return }
        defaults.set(clamped, forKey: daysKey)
        await refresh(in: context)
    }

    /// Replaces the pending reminder from the latest entry. Called when an entry
    /// is saved or deleted, when the app becomes active, and when the setting changes.
    static func refresh(in context: ModelContext, now: Date = .now) async {
        let lastEntryDay = JournalStore.latestEntryDay(in: context)
        center.removePendingNotificationRequests(withIdentifiers: [identifier])
        guard isEnabled, await isAuthorized() else { return }

        var fire = DiaryReminderSchedule.fireDate(lastEntryDay: lastEntryDay, since: since, days: days, now: now)
        #if DEBUG
        // For checking in the simulator: `simctl launch … -debug.diaryReminderSeconds 10`.
        let seconds = defaults.integer(forKey: "debug.diaryReminderSeconds")
        if seconds > 0 { fire = now.addingTimeInterval(TimeInterval(seconds)) }
        #endif
        guard let fire else { return }

        let content = UNMutableNotificationContent()
        content.title = "Tonight's passage"
        if let passage = PassageSequence.passage(for: DateHelpers.reflectionDay(for: fire)) {
            content.subtitle = "\(passage.ref) · \(passage.title)"
            content.body = passage.highlightText
        } else {
            content.body = "Tonight's passage is waiting in the Diary."
        }
        content.sound = .default

        let trigger: UNNotificationTrigger
        #if DEBUG
        if seconds > 0 {
            trigger = UNTimeIntervalNotificationTrigger(timeInterval: TimeInterval(seconds), repeats: false)
        } else {
            trigger = calendarTrigger(fire)
        }
        #else
        trigger = calendarTrigger(fire)
        #endif
        do {
            try await center.add(UNNotificationRequest(identifier: identifier, content: content, trigger: trigger))
            logger.notice("Diary reminder scheduled for \(fire, privacy: .public)")
        } catch {
            logger.error("Scheduling the diary reminder failed: \(error.localizedDescription)")
        }
    }

    private static func calendarTrigger(_ fire: Date) -> UNCalendarNotificationTrigger {
        let components = Calendar.current.dateComponents([.year, .month, .day, .hour, .minute], from: fire)
        return UNCalendarNotificationTrigger(dateMatching: components, repeats: false)
    }

    private static func isAuthorized() async -> Bool {
        switch await center.notificationSettings().authorizationStatus {
        case .authorized, .provisional, .ephemeral:
            return true
        default:
            return false
        }
    }
}
