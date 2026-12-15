import Foundation

enum Packet {
    static func encode(ssid: String, key: String) -> Data? {
        let name = Array(ssid.utf8), secret = Array(key.utf8)
        guard (1...32).contains(name.count), (8...63).contains(secret.count),
              name.allSatisfy({ $0 >= 32 && $0 != 127 }),
              secret.allSatisfy({ (32...126).contains($0) }) else { return nil }
        var data = Data("SBW1".utf8)
        data.append(UInt8(name.count))
        data.append(UInt8(secret.count))
        data.append(contentsOf: name)
        data.append(contentsOf: secret)
        return data
    }

    static func supported(_ info: NSDictionary?) -> Bool {
        guard let prov = info?["prov"] as? [String: Any],
              prov["sec_ver"] as? Int == 2, prov["sec_patch_ver"] as? Int == 1,
              let capabilities = prov["cap"] as? [String] else { return false }
        return capabilities.contains("sb-wifi-v1")
    }

    enum Reply: UInt8 { case testing = 1, saved = 2, failed = 3 }
    static func status(_ data: Data?) -> Reply? {
        guard let data, data.count == 1, let value = data.first else { return nil }
        return Reply(rawValue: value)
    }
}
