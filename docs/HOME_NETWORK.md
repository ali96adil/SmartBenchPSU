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

## Private profile preparation on a computer

Use an interactive local terminal in the checkout. Choose **one** mode.
For router access, run `python3 firmware/scripts/home_profile.py station ~/SmartBenchPrivate`.
For direct access, substitute `private-ap` and choose a separate strong passphrase
of at least 16 characters. The tool asks for the network name and reads the
passphrase twice without echo. No credentials are requested in chat or supplied
on the command line. It refuses existing output folders and Git directories.
Keep the new directory outside shared or cloud-synced folders.

The resulting home-private.csv is sensitive ESP-IDF NVS input, not a firmware
image. Its hex is reversible. Do not upload it, attach it to support reports
or use it to replace a populated device partition. A separately qualified
provisioning process must preserve existing data and verify the exact board
and flash layout before device use. No installation step is authorized here.

## Check or recover a private copy on macOS or Linux

Run these commands from the checkout. The first checks a local file. The
second copies validated records to a new private directory outside Git.

```sh
python3 firmware/scripts/home_profile.py check ~/SmartBenchPrivate/home-private.csv
python3 firmware/scripts/home_profile.py recover ~/SmartBenchPrivate/home-private.csv ~/SmartBenchRecovered
```

Use an owner-only regular file in the generated format (LF line endings,
no extra rows). The checker reports mode and fallback presence without names
or keys. It validates layout, lengths, padding, UTF-8, passphrase rules and
independent fallback credentials. A valid format cannot prove the password
is correct or detect every change to otherwise valid bytes.

If only the fallback value is damaged, append `--station-only` to the
recovery command. This explicitly drops the identified fallback row. A valid
station record, intact header, fallback prefix and final newline are required.
If the primary is damaged, use an intact backup or generate a fresh profile.
Recovery leaves the original untouched. Keep the copy private too. These
commands never connect to a board or modify NVS.

## Evidence

Run `bash firmware/scripts/test_home_adapter.sh` to exercise home.cpp with fake
IDF functions and a deterministic task clock. It checks missing configuration,
retry spacing, acquisition and loss of IP, service restart, partial route
registration failure, AP settings and supervisor revocation. It does not
exercise scheduling, sockets, actual authentication, DHCP or RF behavior.
Two synthetic CSV fixtures were converted in temporary storage with the IDF
NVS generator and checked for the exact binary record. The test size is not
a measurement of the user's board.

## Read-only health fields

The diagnostics JSON includes uptime_s from the monotonic ESP timer and
free_heap_bytes and min_heap_bytes from ESP-IDF. These describe the MCU,
not the power stage. The browser shows hours, minutes, seconds and KiB,
and clears unavailable values. Local station setup requests the DHCP
hostname smartbenchpsu so the router may identify the client. This does
not provide mDNS or guarantee a particular IP address.

## Optional temporary fallback

Add `--fallback` to the station profile command to enter a second SSID and a
different private AP key. This creates an additional fallback_v1 blob in the
same private file. Missing, invalid or reused credentials do not authorize
fallback. Both the generator and the adapter reject identical keys or SSIDs.

After three unsuccessful station intervals the task stops station operation
and starts the private read-only AP for one ten-minute window per outage.
It then stops that AP and returns to station retries. Another window is
eligible after a successful station connection or restart. There is no AP and
station bridge, credential editor or configuration POST. Direct private-ap
mode remains a separate explicit selection with no such time window.
Every new diagnostics request checks the monotonic deadline before routing.
At 600 seconds it rejects the request even if the network task has yet to
poll. In-flight responses and radio shutdown have no hard timing guarantee.
If the listener fails to stop on disconnect, the task revokes access and
exits without opening another listener. The JSON field `fallback_remaining_s`
is rounded up to 1–600 during fallback and null for normal station and direct
AP operation. The bilingual display shows the last sample as MM:SS and hides
it when the sample is missing or invalid.

A fake clock and IDF substitutes tested expiry, return to station, no repeated
window during one outage, stale station disconnect during AP use, key reuse
rejection and service recovery. On a board, Wi-Fi driver event ordering,
power consumption and AP teardown still need verification.

## Recovery after a failed transition

The network task consumes the outage window on the first AP attempt. If
the interface, mode or configuration fails, it returns to station setup.
A failed radio start also requires a successful stop before retrying.
At expiry it closes access and stops the AP before reading station settings.
A missing, malformed or changed-to-AP primary leaves the radio stopped.
Station setup retries every 15 seconds while the supervisor permits it.
Only a fresh station connection makes another fallback eligible. The
station_restarts counter reports station mode starts after a transition
during this boot. It does not count DHCP successes or router restarts.

The listener accepts requests only after all five routes register. Startup
failure with successful cleanup retries after 15 seconds. Failure to stop a
listener or radio ends the task with access revoked. Boot without a valid
profile still stays offline. The host tests inject driver errors, stale
IP events during recovery, missing data, revocation and listener errors.
Actual stop results and event timing remain unverified on the ESP32-S3.

## Offline console summary

Run `python3 firmware/scripts/home_log.py capture.log` locally or pipe an
existing ESP-IDF text log into the same command without a filename. No
serial device is opened. This uses the existing INFO console and changes no
USB or UART settings. Keep raw logs private because other components may
print network details. The parser accepts fixed SB1 event names and uptime
in milliseconds from the home and smartbenchpsu tags, with optional standard
ESP-IDF timestamps and ANSI colors. Added monitor prefixes are unsupported.

The JSON contains counts and at most 32 recent events from the last observed
boot. A partial capture lacks the boot marker. A decreasing timestamp without
a boot marker is discarded and counted. These are historical messages.
Neither the last event nor the absence of an error proves current availability.

| Event | Interpretation |
| --- | --- |
| boot_locked | Software startup checks found control locked. Physical output remains unknown. |
| storage_failed / profile_unavailable | NVS initialization failed or the home record could not be used. |
| station_backoff / station_lost | Waiting before another connection group or closing HTTP after link loss. |
| fallback_start / fallback_end / fallback_failed | Temporary AP started, reached its limit or could not start. |
| station_retry / station_restart | Retrying station setup or restarted the driver. IP is still required. |
| http_retry / station_http / ap_http | Listener retry or routes registered in the specified mode. |
| revoked / service_failed | Supervisor revoked access or the network task stopped after failure. |
