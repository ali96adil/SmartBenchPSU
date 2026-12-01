# Security policy

## Supported versions

Only the latest `main` branch is currently maintained. The campaign branch and any software release candidate are experimental until explicitly tagged and reviewed.

## Reporting a vulnerability

Do not post secrets, Wi-Fi credentials, private dumps, or exploit details in a public issue. Use GitHub's private vulnerability reporting/Security Advisory feature if it is enabled for this repository. Otherwise contact the repository owner through their GitHub profile and include a minimal reproduction without credentials.

## Security boundaries

- The current JSON API is for a software simulator and binds to IPv4 loopback. It has no authentication and must not be exposed to a LAN or Internet.
- The current app does not contain an ESP32 firmware/network service. Do not interpret simulator controls as real-device controls.
- Future device APIs must use authentication, bounded inputs, rate/size limits, credential-safe storage, explicit command authorization, and local safety checks.
- Output must remain disabled after boot, restart, network loss, firmware update, or recovery. Network authorization cannot override hardware protection.
- OTA must verify authenticity and integrity and must use a tested rollback path before any field use.

Please report reproducible security issues without attaching credentials or private device dumps.
