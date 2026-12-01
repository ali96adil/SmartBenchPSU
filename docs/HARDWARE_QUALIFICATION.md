# Hardware qualification checklist

**Current decision: NO-GO for powered integration.** All entries below are pending unless a signed measurement record is added. No physical evidence is inferred from software tests.

| Gate | Evidence needed | Current state |
| --- | --- | --- |
| Board inventory | Photos/revisions, markings, cables, connector and fuse identification | BLOCKED — user away |
| ATX source | Exact output label, original cable/connector details, safe external rail measurements | BLOCKED |
| High-current distribution | Derated wire/connector/fuse coordination and temperature at staged load | BLOCKED |
| Boost converter | Board revision, safe operating envelope, CV/CC behavior, thermal/fan response | BLOCKED |
| DPS5005 | Revision/firmware and V1.4 read-only serial evidence; map and scale validation | BLOCKED |
| Grounding/isolation | Isolation measurement/review across DPS input/output, ESP, USB, sensors and computer | BLOCKED |
| Standby/control | Fused 5VSB regulator; `PS_ON` default off and reset behavior verified without GPIO drive | BLOCKED |
| Independent protection | DC disconnect, OVP and thermal cut-off response tests under controlled fault methods | BLOCKED |
| Firmware/restart | Safe boot, explicit re-enable, watchdog, reset and communication loss tests | NOT IMPLEMENTED |
| Mechanical/thermal | Measured enclosure clearances, airflow direction, guarded terminals, staged thermal run | BLOCKED |

## Required record for each test

Date/time, operator, hardware revision, software commit, instruments and calibration dates, wiring diagram revision, test setup, operating conditions, raw data, observed result, pass/fail/block decision, and reviewer. Stop on unexpected heating, odor, unstable regulation, protection failure, or unexplained communication behavior.

Do not intentionally short the output, open a mains PSU, bypass a fuse/protection device, flash the DPS5005, or leave a test unattended.
