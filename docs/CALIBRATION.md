# Calibration plan

The SmartBenchPSU controller is not a measurement instrument and must not alter the DPS5005 calibration as part of normal operation. No calibration commands or writes are implemented.

Before any future calibration assistance:

1. Verify the exact DPS5005 model/firmware, factory procedure, reference standard requirements and warranty implications.
2. Use a recently calibrated, traceable DMM and suitable current measurement equipment with documented uncertainty.
3. Keep the output physically disconnected from valuable loads; use a current-limited setup and staged points within conservative limits.
4. Record as-found display/readback/reference values, ambient temperature, range, lead arrangement, date and software commit.
5. Compare error to published specifications and repeat measurements. Do not write calibration coefficients based on a single measurement.
6. Obtain a verified backup and vendor recovery path before any persistent calibration write.

Any wizard implemented before these conditions will be advisory/read-only. Battery charging and calibration under load are excluded.
