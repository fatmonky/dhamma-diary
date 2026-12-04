import XCTest
import SwiftData
@testable import DhammaDiary

/// The diary reminder's schedule (spec 11.1).
@MainActor
final class DiaryReminderTests: XCTestCase {
    private let calendar = Calendar.current

    private func date(_ day: Int, _ hour: Int = 0, _ minute: Int = 0, month: Int = 12) -> Date {
        calendar.date(from: DateComponents(year: 2026, month: month, day: day, hour: hour, minute: minute))!
    }

    private func fire(last: Date?, since: Date = Calendar.current.date(from: DateComponents(year: 2026, month: 11, day: 1))!,
                      days: Int = 3, now: Date) -> Date? {
        DiaryReminderSchedule.fireDate(lastEntryDay: last, since: since, days: days, now: now)
    }

    func testFiresAtEightPmThreeDaysAfterTheLatestEntry() {
        // An entry on Monday 7 Dec: Thursday 10 Dec at 8pm.
        XCTAssertEqual(fire(last: date(7), now: date(7, 22)), date(10, 20))
    }

    func testDaysAreAdjustable() {
        XCTAssertEqual(fire(last: date(7), days: 2, now: date(7, 22)), date(9, 20))
        XCTAssertEqual(fire(last: date(7), days: 7, now: date(7, 22)), date(14, 20))
    }

    func testDaysAreClampedToTwoToSeven() {
        XCTAssertEqual(fire(last: date(7), days: 1, now: date(7, 22)), date(9, 20))
        XCTAssertEqual(fire(last: date(7), days: 30, now: date(7, 22)), date(14, 20))
    }

    func testAnEntryAfterMidnightCountsForTheDayBefore() {
        // Written at 1:30am on 8 Dec, it belongs to the reflection day of 7 Dec,
        // so the reminder counts from the 7th.
        let reflectionDay = DateHelpers.reflectionDay(for: date(8, 1, 30))
        XCTAssertEqual(reflectionDay, date(7))
        XCTAssertEqual(fire(last: reflectionDay, now: date(8, 1, 30)), date(10, 20))
    }

    func testTurningItOnLaterStartsTheCountAfresh() {
        // Last entry in November, turned on 7 Dec: counts from the 7th.
        XCTAssertEqual(fire(last: date(20, month: 11), since: date(7), now: date(7, 9)), date(10, 20))
    }

    func testANewUserIsCountedFromTheDayItWasTurnedOn() {
        XCTAssertEqual(fire(last: nil, since: date(7), now: date(7, 9)), date(10, 20))
    }

    func testFiresOnlyOnce() {
        // Once 8pm on the 10th has passed with no new entry, nothing is scheduled.
        XCTAssertNil(fire(last: date(7), now: date(10, 20, 1)))
        XCTAssertNil(fire(last: date(7), now: date(12, 9)))
        // Up to that moment it's still ahead.
        XCTAssertEqual(fire(last: date(7), now: date(10, 19, 59)), date(10, 20))
    }

    func testANewEntryMovesItOn() {
        XCTAssertEqual(fire(last: date(9), now: date(9, 21)), date(12, 20))
    }

    func testLatestEntryDayIsTheNewestEntry() throws {
        let container = try DhammaDiaryStore.makeContainer(inMemory: true)
        let context = container.mainContext
        XCTAssertNil(JournalStore.latestEntryDay(in: context))

        let copy = JournalPassageCopy(passageID: "p", passageRef: "AN 1.1", passageTitle: "T", question: "Q")
        for day in [date(3), date(7), date(5)] {
            JournalStore.save(text: "x", day: day, currentDay: day, passage: copy, now: day, in: context)
        }
        XCTAssertEqual(JournalStore.latestEntryDay(in: context), date(7))
    }
}
