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
