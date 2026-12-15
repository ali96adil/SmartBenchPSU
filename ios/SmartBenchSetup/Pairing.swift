import Foundation
import Observation
import ESPProvision

@MainActor @Observable
final class Pairing {
    var username = ""
    var proof = ""
    var ssid = ""
    var key = ""
    private(set) var busy = false
    private(set) var message = "فعّل وضع الإعداد على جهاز واحد قريب."
    @ObservationIgnored private var device: ESPDevice?
    @ObservationIgnored private var generation = UUID()
    @ObservationIgnored private var packet: Data?

    var ready: Bool {
        !busy && !username.isEmpty && !proof.isEmpty && Packet.encode(ssid: ssid, key: key) != nil
    }

    func start() {
        guard ready else { return }
        let id = UUID()
        generation = id
        busy = true
        packet = Packet.encode(ssid: ssid, key: key)
        key = ""
        self.message = "جارٍ البحث عن الجهاز عبر البلوتوث…"
        Task { [weak self] in
            try? await Task.sleep(for: .seconds(45))
            guard let self, self.generation == id else { return }
            self.finish("انتهت المهلة. لم نتأكد من حفظ الشبكة.")
        }
        ESPProvisionManager.shared.searchESPDevices(devicePrefix: "SmartBenchPSU",
                                                    transport: .ble, security: .secure2) { [weak self] list, error in
            Task { @MainActor in
                guard let self, self.generation == id, self.device == nil else { return }
                guard error == nil, let list, list.count == 1, let match = list.first,
                      match.name == "SmartBenchPSU" else {
                    self.finish("تعذّر تحديد جهاز واحد. تأكد من البلوتوث ووضع الإعداد.")
                    return
                }
                self.device = match
                match.username = self.username
                match.proofOfPossession = self.proof
                self.proof = ""
                self.message = "جارٍ التحقق من رمز الاقتران…"
                match.connect { [weak self] result in
                    Task { @MainActor in
                        guard let self, self.generation == id else { return }
                        guard case .connected = result, let peer = self.device,
                              Packet.supported(peer.versionInfo), peer.isSessionEstablished() else {
                            self.finish("لم يكتمل الاتصال الآمن. تحقق من الجهاز ورمز الاقتران.")
                            return
                        }
                        self.submit(peer, id)
                    }
                }
            }
        }
    }

    private func submit(_ peer: ESPDevice, _ id: UUID) {
        guard let payload = packet else { return }
        packet = nil
        self.message = "جارٍ إرسال إعدادات الشبكة…"
        peer.sendData(path: "sb-wifi", data: payload) { [weak self] data, error in
            Task { @MainActor in
                guard let self, self.generation == id else { return }
                guard error == nil, Packet.status(data) == .testing else {
                    self.finish("لم يؤكد الجهاز استلام الإعدادات.")
                    return
                }
                self.message = "الجهاز يجرّب الشبكة. أبقِ التطبيق مفتوحاً."
                self.poll(id)
            }
        }
    }

    private func poll(_ id: UUID) {
        Task { [weak self] in
            try? await Task.sleep(for: .seconds(1))
            guard let self, self.generation == id, let peer = self.device else { return }
            peer.sendData(path: "sb-status", data: Data([1])) { [weak self] data, error in
                Task { @MainActor in
                    guard let self, self.generation == id else { return }
                    switch error == nil ? Packet.status(data) : nil {
                    case .testing: self.poll(id)
                    case .saved: self.finish("أكد الجهاز حفظ الشبكة الجديدة.")
                    case .failed: self.finish("فشلت تجربة الشبكة. تحقق من بيانات الراوتر.")
                    case nil: self.finish("تعذّر التحقق من حالة الحفظ.")
                    }
                }
            }
        }
    }

    func cancel() {
        proof = ""
        key = ""
        if busy { finish("أُغلق الاتصال. حالة الحفظ غير مؤكدة.") }
    }

    private func finish(_ text: String) {
        generation = UUID()
        busy = false
        message = text
        proof = ""
        key = ""
        packet = nil
        ESPProvisionManager.shared.stopESPDevicesSearch()
        device?.proofOfPossession = nil
        device?.username = nil
        device?.disconnect()
        device = nil
    }
}
