import SwiftUI

@main
struct SmartBenchSetupApp: App {
    var body: some Scene {
        WindowGroup { SetupView().environment(\.layoutDirection, .rightToLeft) }
    }
}

private struct SetupView: View {
    @State private var model = Pairing()
    @Environment(\.scenePhase) private var phase
    var body: some View {
        NavigationStack {
            Form {
                Section {
                    Label("SmartBenchPSU", systemImage: "powerplug.fill")
                        .font(.headline).foregroundStyle(.teal)
                    Text(model.message).accessibilityLabel(model.message)
                    if model.busy { ProgressView() }
                } header: { Text("حالة الاتصال") }
                Group {
                    Section {
                        TextField("اسم مستخدم الجهاز", text: $model.username)
                        SecureField("رمز الاقتران الخاص بالجهاز", text: $model.proof)
                    } header: { Text("الاقتران بالبلوتوث") }
                    Section {
                        TextField("اسم شبكة المنزل", text: $model.ssid)
                        SecureField("كلمة مرور الشبكة", text: $model.key)
                    } header: { Text("شبكة واي فاي") } footer: {
                        Text("الاسم حتى ٣٢ بايت. كلمة المرور من ٨ إلى ٦٣ محرفاً إنجليزياً أو رقماً أو رمزاً مطبوعاً.")
                    }
                }
                .disabled(model.busy)
                .textInputAutocapitalization(.never)
                .autocorrectionDisabled()
                Section {
                    if model.busy {
                        Button("إيقاف الاتصال", role: .cancel) { model.cancel() }
                    } else {
                        Button { model.start() } label: {
                            Label("تجربة الشبكة وحفظها", systemImage: "wifi")
                                .frame(maxWidth: .infinity)
                        }
                        .buttonStyle(.borderedProminent)
                        .controlSize(.large)
                        .disabled(!model.ready)
                    }
                } footer: {
                    Text("نسخة تطوير لإعداد الشبكة فقط. لا تتحكم بخرج الطاقة.")
                }
            }
            .navigationTitle("إعداد الشبكة")
            .scrollDismissesKeyboard(.interactively)
            .onChange(of: phase) { if phase == .background { model.cancel() } }
        }
        .tint(.teal)
    }
}
