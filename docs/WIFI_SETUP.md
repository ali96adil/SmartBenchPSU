# Phone Wi-Fi setup transaction

This component handles an authenticated exchange after a phone transport
has decoded its messages. It runs in host tests and is compiled into the
device_runtime component. No BLE advertising, GATT service, setup HTTP
endpoint, encrypted NVS writer or radio trial is active in app_main.
The existing read-only home AP never accepts credentials.

## Adapter contract

1. A single serialized owner handles network events. Start only in
   SetupRequired with local authorization, authenticated transport,
   device identity, encrypted storage and independent output-off evidence.
   Conditions and the monotonic clock must originate on the device.
2. Pass the session generation and selected transport with every input.
   Convert the decoded SSID and key to the station record described in
   HOME_NETWORK.md. This record is internal and does not define an
   over-the-air protocol. Only ordered contiguous chunks are accepted.
3. TrialPort copies the temporary station into RAM before try_station
   returns. The setup buffer is wiped immediately. Do not log credentials,
   reuse the diagnostic AP as a setup portal or persist a trial in the driver.
4. Poll even during silence. Cancel on disconnect. Report connected only
   after verifying the candidate's association and usable IP for the same
   generation. An unrelated IP event is insufficient. The trial has a
   15-second limit within the overall pairing deadline.
5. Port calls must be bounded and non-reentrant. Only commit_verified
   may atomically replace the saved profile. On failure keep the previous
   profile intact. Discard temporary credentials on every terminal path.
   RestoreFailed requires recovery before a fresh owner can be created.
   After cancellation, restart the owner with the actual saved-network
   status when offline. Never resume an old phone session.

The test covers 99 split points for each transport, invalid and repeated
chunks, stale callbacks, replay, failed trial and storage operations, time
regression, expiry and lost authorization. The fake port does not establish
physical rollback, encryption, BLE compatibility or persistent storage safety.

## BLE adapter

The separate ESP32-S3 NimBLE compile job builds ble_setup.cpp with ESP-IDF
protocomm Security 2. It does not distribute a second firmware image.
The development app does not advertise. Its unencrypted home store cannot
authorize this service. The standard Wi-Fi provisioning manager would select
flash storage during configuration, so this adapter uses a custom endpoint
and leaves the existing trial policy in charge.

One serialized owner supplies local authorization, independently verified
output-off, device identity and encrypted storage status. Supply per-device
SRP salt and verifier buffers whose lifetime extends through successful
close. Never use the host test's dummy values. After authenticated session
establishment, the owner passes trusted session status to tick, closes on
disconnect and keeps retrying close if the transport fails to stop. The
instance must remain alive while callbacks can run. Do not start another
transport or client until teardown succeeds.

The test service UUID is 4253ff50-82aa-46b4-8bbf-b5298434e112. Its
prov-session and sb-wifi characteristics replace ff50 with ff51 and ff52.
Use protocomm Security 2 on prov-session. The decrypted sb-wifi request
contains ASCII SBW1, one byte each of SSID and password byte lengths,
then exactly those bytes in order. The encrypted response contains 01
for queued only. One request is accepted per window. This is a custom
endpoint requiring client integration. It is not a claim of compatibility
with a stock mobile app. The device still needs event wiring, key
provisioning, encrypted storage, a qualified radio owner and phone testing.

Host test: `bash firmware/scripts/test_ble_setup.sh`. It injects the decoded
message after a simulated security provider. It exercises cancellation and
expiry, but does not perform a BLE handshake or test radio behavior.

## iPhone wire contract

The SwiftUI project is under ios. Characteristic ff53 serves proto-ver
with Security 2 patch 1 and the sb-wifi-v1 capability. The encrypted
sb-status characteristic ff54 accepts a single 01 query byte. Responses
are 00 idle, 01 testing, 02 verified and saved, 03 failed. The phone
waits for 02 after the initial queue receipt. End the window on disconnect,
revocation or expiry. The fixture transfers an Arabic network name encoded
by Swift to the real C++ callback under a mock transport.

### Station trial adapter

The optional NimBLE build includes StationTrial. Use only with an idle,
exclusive STA, automatic reconnect disabled and prior events drained.
Pass the original trial generation and IP event to got_ip on the owner task.
Never label queued events with the latest generation. The adapter rechecks
the interface, IP, AP name and authentication mode before asking VerifiedStore
to replace the profile atomically. It restores the idle RAM configuration on
failure and blocks reuse on restore failure. The default image supplies no
encrypted store or event dispatcher. The home diagnostics profile is separate.
Run bash firmware/scripts/test_station_trial.sh for injected driver scenarios.
