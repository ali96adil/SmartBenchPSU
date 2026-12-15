# Local button policy

LocalPanel consumes the existing guarded board interface. It is compiled with
device_runtime and exercised by the host tests. There is no GPIO mapping or
active panel task on the development board. The timing defaults below are
provisional. They have only been tested with synthetic inputs.

| Input | Software behavior |
| --- | --- |
| Held at boot or after input loss | Release all buttons for 30 ms before arming. OFF always works as a software request. |
| Enable | Hold continuously for 800 ms while Ready. A shorter press is ignored. Only DeviceRuntime may accept the request. |
| Disable or conflicting inputs | Clear the software request on the first sample, then require release. |
| Standby | Clear the request immediately. A hold of 800 ms from an armed panel emits one standby event without changing ATX power. |
| Read failure, stale, repeated or reversed capture, future time or sampling gap over 100 ms | Clear the software request and require a new release. |

The serialized owner must create a new panel per boot, use the same board
profile for the runtime and guarded services, and provide a new sample each
poll on the owner's monotonic clock. Both capture time and owner time must
satisfy the hold and release durations. Keep the independent runtime poll.
An input failure or OFF event must take priority over other requests in
the same cycle. No button clears a fault. A software disable neither verifies
a disconnected load nor replaces the independent emergency cutoff.
