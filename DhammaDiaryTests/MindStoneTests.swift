import XCTest
@testable import DhammaDiary

/// The stone a Today check-in logs, and its mini stone's shade (spec 9.12).
final class MindStoneTests: XCTestCase {
    func testANoisyMindLogsABlackStone() {
        XCTAssertEqual(MindDaySummary.stoneType(for: 100), .black)
        XCTAssertEqual(MindDaySummary.stoneType(for: 51), .black)
    }

    func testAStillMindLogsAWhiteStone() {
        XCTAssertEqual(MindDaySummary.stoneType(for: 0), .white)
        XCTAssertEqual(MindDaySummary.stoneType(for: 49), .white)
    }

    func testExactlyInBetweenLogsNoStone() {
        XCTAssertNil(MindDaySummary.stoneType(for: 50))
    }

    func testMiniStoneShadeRunsFromWhiteToBlack() {
        XCTAssertEqual(MindDaySummary.stoneWhite(for: 0), 1)
        XCTAssertEqual(MindDaySummary.stoneWhite(for: 100), 0)
        XCTAssertEqual(MindDaySummary.stoneWhite(for: 25), 0.75)
        XCTAssertEqual(MindDaySummary.stoneWhite(for: 140), 0)
    }
}
