import Foundation

/// The plain line under the day's mind chart and on Tonight (spec 9.3),
/// e.g. "3 check-ins today. Stillest at 2:10 PM, noisiest at 9:40 AM."
struct MindDaySummary: Equatable {
    struct Sample: Equatable {
        let timestamp: Date
        let noise: Double
    }

    let samples: [Sample]

    /// Nil when there are no check-ins; nothing is shown then.
    init?(samples: [Sample]) {
        guard !samples.isEmpty else { return nil }
        self.samples = samples.sorted { $0.timestamp < $1.timestamp }
    }

    init?(checks: [MindCheck]) {
        self.init(samples: checks.map { Sample(timestamp: $0.timestamp, noise: $0.noise) })
    }

    func text(time: (Date) -> String = DateHelpers.timeString(for:)) -> String {
        let count = samples.count
        if count == 1 {
            return "1 check-in today, at \(time(samples[0].timestamp))."
        }
        // The first of equal values wins, so the line stays stable.
        let stillest = samples.min { $0.noise < $1.noise }!
        let noisiest = samples.max { $0.noise < $1.noise }!
        if stillest.noise == noisiest.noise {
            return "\(count) check-ins today, all about the same."
        }
        return "\(count) check-ins today. Stillest at \(time(stillest.timestamp)), noisiest at \(time(noisiest.timestamp))."
    }

    /// Press-and-slide on Today's stone (spec 9.6): the press starts in
    /// between (50); sliding up `up` points is fully noisy (100), down
    /// `down` points fully still (0). `dy` is negative upwards.
    static func noise(forSlide dy: Double, up: Double, down: Double) -> Double {
        guard up > 0, down > 0 else { return 50 }
        let value = dy < 0 ? 50 - dy / up * 50 : 50 - dy / down * 50
        return min(max(value, 0), 100)
    }

    /// The stone a slide on Today logs with its check-in (spec 9.12): above
    /// the midline (noisier than in between) a black stone, below it a white
    /// one, and none exactly in between.
    static func stoneType(for noise: Double) -> StoneType? {
        if noise > 50 { return .black }
        if noise < 50 { return .white }
        return nil
    }

    /// The mini stone's shade in the day's chart (spec 9.12): white when
    /// still (0), black when noisy (100).
    static func stoneWhite(for noise: Double) -> Double {
        1 - min(max(noise, 0), 100) / 100
    }

    /// Words for a slider position, used on screen and by VoiceOver.
    static func word(for noise: Double) -> String {
        switch noise {
        case ..<20: return "Very still"
        case ..<40: return "Fairly still"
        case ..<60: return "In between"
        case ..<80: return "Fairly noisy"
        default: return "Very noisy"
        }
    }
}
