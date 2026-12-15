import Foundation
let key = "12345678"
let name = "بيتي"
let bytes = Packet.encode(ssid: name, key: key)!
precondition(bytes == Data([83,66,87,49,8,8]) + Data(name.utf8) + Data(key.utf8))
precondition(Packet.encode(ssid: "", key: key) == nil)
precondition(Packet.encode(ssid: "a", key: "123") == nil)
precondition(Packet.encode(ssid: String(repeating: "ب", count: 17), key: key) == nil)
precondition(Packet.status(Data([1])) == .testing && Packet.status(Data([2])) == .saved)
precondition(Packet.status(Data([3])) == .failed && Packet.status(Data([2,1])) == nil)
precondition(!Packet.supported(["prov":["sec_ver":1]]))
precondition(Packet.supported(["prov":["sec_ver":2,"sec_patch_ver":1,"cap":["sb-wifi-v1"]]]))
try bytes.write(to: URL(fileURLWithPath: CommandLine.arguments[1]))
