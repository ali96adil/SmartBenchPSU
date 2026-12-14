# Home monitoring

The simple home path uses Wi-Fi access as the boundary for a read-only status
page. No cloud, account, TLS certificate or extra app password is required.
Only use a trusted isolated network. Anyone on it can see, and a network
attacker could alter, HTTP responses. Never forward the port. The page cannot
prove a physical OFF condition. The board and app are unqualified for flashing.

An explicit local NVS blob in namespace sb_home, key wifi_v1, selects one mode.
Its bytes are version 1, mode (1 station or 2 private AP), SSID byte count,
passphrase byte count, 32 SSID bytes and 64 key bytes, both zero padded.
The private record is sensitive. NVS is unencrypted. It is read separately
from device limits. No credential is embedded in CI or accepted over HTTP.
A missing or invalid record leaves the radio off. The adapter uses RAM storage
for Wi-Fi and does not erase NVS. Do not overwrite a populated NVS partition.

Station mode requires WPA2 or stronger. It waits for an IP before serving.
Loss of IP closes access and schedules retries (three 15-second intervals,
then a 60-second pause). Private AP mode uses a separate WPA2 key and one
client. It is a direct view, not a setup portal. The adapter never shares
the router password as an AP key. Do not reuse that password manually.
The pre-existing managed provisioning policy stays separate and inactive.

A low-priority task handles Wi-Fi and HTTP. The safety supervisor can revoke
the service. HTTP only exposes read-only development diagnostics when the
runtime is fault-latched with no output capability or request. No live readings,
power commands or credential changes are implemented in that service.
Hardware tests still needed include association, DHCP, dropout, AP visibility,
memory headroom and watchdog behavior under traffic. No hardware tests run.
