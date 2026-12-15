# SmartBench setup for iPhone

Open SmartBenchSetup.xcodeproj with Xcode. The app targets iOS 17+, uses the
pinned ESPProvision package, and stores no credentials in preferences. Enter
the per-device Security 2 username and pairing code separately from the router
SSID and passphrase. Only one nearby SmartBenchPSU should be advertising.
The client checks version 2, patch 1 and the custom capability before sending
credentials. A queue acknowledgement starts polling. Only status 02 reports
a saved network. Cancellation or timeout cannot prove the result.

This is an unsigned development client. No signing team, device identity or
personal credentials are included. Default firmware does not advertise. Its
future provisioning owner must bind the actual phone session and implement
the encrypted trial store described in docs/WIFI_SETUP.md. Simulator builds
and fixture tests cannot establish an over-the-air connection. Verify device
identity provisioning, library logging, background transitions, failed pairing,
persistence and physical BLE interoperability before using real credentials.
