import SwiftUI

/// Throwaway test. Shares its Documents folder, lists the logs the watch left there and writes
/// today.txt for the watch to read. Nothing here touches Dhamma Diary.
@main
struct FolderTestApp: App {
    var body: some Scene { WindowGroup { ContentView() } }
}

struct WatchLog: Decodable, Identifiable {
    let id: Int
    /// Seconds: when the button was pressed on the watch.
    let time: Double
    /// Milliseconds: when the Pebble app wrote the file.
    let savedAt: Double
    let firmware: String

    var pressed: Date { Date(timeIntervalSince1970: time) }
    var saved: Date { Date(timeIntervalSince1970: savedAt / 1000) }
}

struct ContentView: View {
    @Environment(\.scenePhase) private var scenePhase
    @State private var logs: [WatchLog] = []
    @State private var unreadable: [String] = []
    @State private var message = ""
    @State private var problem = ""

    private let folder = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)[0]
    private let build = Bundle.main.infoDictionary?["CFBundleVersion"] as? String ?? "?"

    var body: some View {
        NavigationStack {
            List {
                Section("Message for the watch") {
                    Text(message)
                    Button("Write a new message") { writeMessage() }
                }
                if !problem.isEmpty { Text(problem) }
                Section("Logs from the watch: \(logs.count)") {
                    ForEach(logs, id: \.pressed.timeIntervalSince1970) { log in
                        VStack(alignment: .leading) {
                            Text("#\(log.id) pressed \(log.pressed.formatted(date: .omitted, time: .standard))")
                            Text("saved \(log.saved.formatted(date: .omitted, time: .standard)) · watch firmware \(log.firmware)")
                                .font(.footnote).foregroundStyle(.secondary)
                        }
                    }
                }
                if !unreadable.isEmpty {
                    Section("Could not read") { ForEach(unreadable, id: \.self) { Text($0) } }
                }
            }
            .navigationTitle("Folder Test, build \(build)")
            .refreshable { load() }
        }
        .onChange(of: scenePhase, initial: true) { _, phase in
            guard phase == .active else { return }
            if message.isEmpty { writeMessage() }
            load()
        }
    }

    private func writeMessage() {
        let text = "build \(build), \(Date.now.formatted(date: .omitted, time: .standard))"
        do {
            try Data(text.utf8).write(to: folder.appending(path: "today.txt"), options: .atomic)
            message = text
            problem = ""
        } catch {
            problem = "Could not write: \(error.localizedDescription)"
        }
    }

    private func load() {
        do {
            let files = try FileManager.default.contentsOfDirectory(at: folder, includingPropertiesForKeys: nil)
                .filter { $0.lastPathComponent.hasPrefix("log-") }
            var read: [WatchLog] = []
            var bad: [String] = []
            for file in files {
                if let data = try? Data(contentsOf: file), let log = try? JSONDecoder().decode(WatchLog.self, from: data) {
                    read.append(log)
                } else {
                    bad.append(file.lastPathComponent)
                }
            }
            logs = read.sorted { $0.time > $1.time }
            unreadable = bad
        } catch {
            problem = "Could not list the folder: \(error.localizedDescription)"
        }
    }
}
