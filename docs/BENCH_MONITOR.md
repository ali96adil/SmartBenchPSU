# Read-only bench monitoring

Run `bash firmware/scripts/test_bench_monitor.sh` on a host. The fixture uses
synthetic board evidence, temperatures, timing, firmware and FC03 frames.
None of those values is an installation default.

## Integration

A worker calls acquire with the qualified profile and a bounded exchange
adapter. It sends only the existing FC03 request and performs one attempt.
Supply a temperature sample with explicit sensor success and independently
observed output state. Do not copy the DPS flag into the independent field.
Use one monotonic clock and timestamp the start of the read. The worker
submits the observation to the single-producer slot. Keep the serialized
owner polling service even during silence. This task must never wait for
a UART response. It must use the same profile and limits as the worker.
Board fan requests must be nonblocking. Use a new monitor and slot per boot.

The runtime compares model, firmware, protection, independent readback and
timestamps. The oldest sample controls freshness. Power is derived from the
measured voltage and current. MQTT and SCPI consume the same readback.
An unknown or mismatched output, unexpected ON, invalid sensor, communication
loss or dropped sample clears the software request and latches a fault.
A fresh sample and explicit acknowledgement are needed before reuse.

The fan uses separately supplied stop, start and trip temperatures.
It requests cooling while output is ON, during faults and on sensor loss.
Fan command acceptance is not a tachometer measurement. Hardware cutoff,
sensor accuracy, actual fan rotation, real-world timing and UART isolation
are unverified. This component has no installed driver or board task.
