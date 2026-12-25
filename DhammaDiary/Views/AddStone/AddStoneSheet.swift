import SwiftUI
import SwiftData

struct AddStoneSheet: View {
    @Environment(\.modelContext) private var modelContext
    @Environment(\.dismiss) private var dismiss

    let stoneType: StoneType
    var notePlaceholder: String = "What happened?"
    var onSave: (() -> Void)? = nil

    @AppStorage("stone.customRootDescriptors.white") private var whiteCustomRootDescriptors = ""
    @AppStorage("stone.customRootDescriptors.black") private var blackCustomRootDescriptors = ""

    @State private var note: String = ""
    @State private var selectedTime: Date = .now
    @State private var selectedRoots: Set<StoneRoot> = []
    @State private var selectedCustomRootDescriptors: Set<String> = []
    @State private var customRootDescriptor = ""
    @State private var selectedIntensity: StoneIntensity?
    @FocusState private var noteFocused: Bool
    @FocusState private var descriptorFocused: Bool

    private var savedCustomRootDescriptors: [String] {
        customRootDescriptorStorage
            .split(separator: "\n")
            .map { String($0).trimmingCharacters(in: .whitespacesAndNewlines) }
            .filter { !$0.isEmpty }
    }

    private var customRootDescriptorStorage: String {
        get {
            stoneType == .white ? whiteCustomRootDescriptors : blackCustomRootDescriptors
        }
        nonmutating set {
            if stoneType == .white {
                whiteCustomRootDescriptors = newValue
            } else {
                blackCustomRootDescriptors = newValue
            }
        }
    }

    var body: some View {
        NavigationStack {
            ScrollViewReader { proxy in
            Form {
                Section {
                    HStack {
                        StoneIcon(type: stoneType, size: 32)
                        Text(stoneType == .white ? "White Stone" : "Black Stone")
                            .font(.headline)
                    }
                }

                Section("Date") {
                    DatePicker(
                        "Date",
                        selection: $selectedTime,
                        displayedComponents: .date
                    )
                    .datePickerStyle(.compact)
                }

                Section("Time") {
                    DatePicker(
                        "Time",
                        selection: $selectedTime,
                        displayedComponents: .hourAndMinute
                    )
                    .datePickerStyle(.compact)
                }

                Section("Note (optional)") {
                    TextEditor(text: $note)
                        .focused($noteFocused)
                        .frame(minHeight: 100)
                        .id(Self.noteID)
                        .overlay(alignment: .topLeading) {
                            if note.isEmpty {
                                Text(notePlaceholder)
                                    .foregroundStyle(.tertiary)
                                    .padding(.top, 8)
                                    .padding(.leading, 4)
                                    .allowsHitTesting(false)
                            }
                        }
                }

                Section("Root (optional)") {
                    MultiTagChipGroup(
                        options: StoneRoot.allowed(for: stoneType),
                        selection: $selectedRoots
                    )

                    if !savedCustomRootDescriptors.isEmpty {
                        VStack(alignment: .leading, spacing: 8) {
                            Text("Saved descriptors")
                                .font(.caption)
                                .foregroundStyle(.secondary)
                            CustomRootChipGroup(
                                options: savedCustomRootDescriptors,
                                selection: $selectedCustomRootDescriptors
                            )
                        }
                        .padding(.top, 6)
                    }

                    TextField("Add your own root descriptor", text: $customRootDescriptor)
                        .textInputAutocapitalization(.never)
                        .autocorrectionDisabled()
                        .focused($descriptorFocused)
                        .submitLabel(.done)
                        .onSubmit { descriptorFocused = false }
                }

                Section("Intensity (optional)") {
                    TagChipGroup(
                        options: StoneIntensity.allCases,
                        selection: $selectedIntensity
                    )
                    .id(Self.intensityID)
                }
            }
            .scrollDismissesKeyboard(.interactively)
            // Keep the note's last line above the keyboard as it grows (PJ, 22 Dec 2026).
            .onChange(of: note) { _, _ in
                guard noteFocused else { return }
                withAnimation(.easeOut(duration: 0.15)) { proxy.scrollTo(Self.noteID, anchor: .bottom) }
            }
            .onChange(of: noteFocused) { _, focused in
                guard focused else { return }
                // After the keyboard has come up.
                Task { @MainActor in
                    try? await Task.sleep(for: .milliseconds(350))
                    withAnimation { proxy.scrollTo(Self.noteID, anchor: .bottom) }
                }
            }
            // Typing a descriptor shouldn't hide Intensity under the keyboard (PJ, 25 Dec 2026).
            .onChange(of: descriptorFocused) { _, focused in
                guard focused else { return }
                Task { @MainActor in
                    try? await Task.sleep(for: .milliseconds(350))
                    withAnimation { proxy.scrollTo(Self.intensityID, anchor: .bottom) }
                }
            }
            #if DEBUG
            // `-debug.focusDescriptor YES` focuses the root descriptor field, for screenshots.
            .onAppear {
                guard UserDefaults.standard.bool(forKey: "debug.focusDescriptor") else { return }
                Task { @MainActor in
                    try? await Task.sleep(for: .milliseconds(800))
                    descriptorFocused = true
                }
            }
            #endif
            }
            .navigationTitle("Add Stone")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .cancellationAction) {
                    Button("Cancel") { dismiss() }
                }
                ToolbarItem(placement: .confirmationAction) {
                    Button("Save") {
                        let generator = UINotificationFeedbackGenerator()
                        generator.notificationOccurred(.success)
                        let stone = Stone(
                            type: stoneType,
                            note: note,
                            timestamp: selectedTime,
                            roots: selectedRootsInDisplayOrder(),
                            rootDescriptor: customRootDescriptorsForSave().joined(separator: "\n"),
                            intensity: selectedIntensity
                        )
                        rememberCustomRootDescriptors(customRootDescriptorsForSave())
                        modelContext.insert(stone)
                        dismiss()
                        DispatchQueue.main.async {
                            onSave?()
                        }
                    }
                }
            }
        }
    }

    private static let noteID = "note"
    private static let intensityID = "intensity"

    private func selectedRootsInDisplayOrder() -> [StoneRoot] {
        StoneRoot.allowed(for: stoneType).filter { selectedRoots.contains($0) }
    }

    private func customRootDescriptorsForSave() -> [String] {
        var descriptors = savedCustomRootDescriptors.filter { selectedCustomRootDescriptors.contains($0) }
        let trimmed = customRootDescriptor.trimmingCharacters(in: .whitespacesAndNewlines)
        if !trimmed.isEmpty, !descriptors.contains(trimmed) {
            descriptors.append(trimmed)
        }
        return descriptors
    }

    private func rememberCustomRootDescriptors(_ descriptors: [String]) {
        let existing = savedCustomRootDescriptors
        let combined = existing + descriptors.filter { !existing.contains($0) }
        customRootDescriptorStorage = combined.joined(separator: "\n")
    }
}

private struct MultiTagChipGroup<Option: StoneTagOption>: View {
    let options: [Option]
    @Binding var selection: Set<Option>

    private let columns = [
        GridItem(.adaptive(minimum: 110), spacing: 8, alignment: .leading)
    ]

    var body: some View {
        LazyVGrid(columns: columns, alignment: .leading, spacing: 8) {
            ForEach(options, id: \.self) { option in
                Button {
                    if selection.contains(option) {
                        selection.remove(option)
                    } else {
                        selection.insert(option)
                    }
                } label: {
                    TagChipLabel(
                        title: option.displayName,
                        isSelected: selection.contains(option)
                    )
                }
                .buttonStyle(.plain)
            }
        }
        .padding(.vertical, 4)
    }
}

private struct CustomRootChipGroup: View {
    let options: [String]
    @Binding var selection: Set<String>

    private let columns = [
        GridItem(.adaptive(minimum: 110), spacing: 8, alignment: .leading)
    ]

    var body: some View {
        LazyVGrid(columns: columns, alignment: .leading, spacing: 8) {
            ForEach(options, id: \.self) { option in
                Button {
                    if selection.contains(option) {
                        selection.remove(option)
                    } else {
                        selection.insert(option)
                    }
                } label: {
                    TagChipLabel(title: option, isSelected: selection.contains(option))
                }
                .buttonStyle(.plain)
            }
        }
        .padding(.vertical, 4)
    }
}

private struct TagChipGroup<Option: StoneTagOption>: View {
    let options: [Option]
    @Binding var selection: Option?

    private let columns = [
        GridItem(.adaptive(minimum: 110), spacing: 8, alignment: .leading)
    ]

    var body: some View {
        LazyVGrid(columns: columns, alignment: .leading, spacing: 8) {
            ForEach(options, id: \.self) { option in
                Button {
                    selection = selection == option ? nil : option
                } label: {
                    TagChipLabel(title: option.displayName, isSelected: selection == option)
                }
                .buttonStyle(.plain)
            }
        }
        .padding(.vertical, 4)
    }
}

private struct TagChipLabel: View {
    let title: String
    let isSelected: Bool

    var body: some View {
        Text(title)
            .font(.subheadline)
            .lineLimit(1)
            .minimumScaleFactor(0.85)
            .padding(.horizontal, 12)
            .padding(.vertical, 7)
            .frame(maxWidth: .infinity)
            .background(
                Capsule()
                    .fill(isSelected ? Color.primary.opacity(0.12) : Color.clear)
            )
            .overlay(
                Capsule()
                    .stroke(Color.secondary.opacity(isSelected ? 0.45 : 0.25), lineWidth: 1)
            )
    }
}
