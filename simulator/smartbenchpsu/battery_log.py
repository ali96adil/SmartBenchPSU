"""Read-only observation of simulated supply output. Never drives the model."""
from collections import deque
import math
from .model import Fault, OutputState, SimulatorError


def profile(data):
    if not isinstance(data, dict) or set(data) != {"chemistry", "series", "capacity_ah", "bms"}:
        raise ValueError("expected chemistry, series, capacity_ah and bms")
    series, capacity = data["series"], data["capacity_ah"]
    if (data["chemistry"] not in ("Li-ion", "LiFePO4")
            or data["bms"] not in ("unknown", "present", "absent")
            or type(series) is not int or not 1 <= series <= 256
            or type(capacity) not in (int, float) or not 0 < capacity <= 100000
            or not math.isfinite(capacity)):
        raise ValueError("invalid battery metadata")
    return dict(data)


class BatteryLog:
    def __init__(self):
        self.active = None
        self.history = deque(maxlen=20)
        self.serial = 0

    def start(self, data, model, now):
        meta = profile(data)
        if self.active or model.output_state != OutputState.ON or model.active_fault != Fault.NONE:
            raise SimulatorError("recording requires running fault-free simulator output")
        first = model.sample()
        if first.fault != Fault.NONE or first.output != OutputState.ON:
            raise SimulatorError("no valid initial sample")
        self.serial += 1
        self.active = dict(id=self.serial, profile=meta, elapsed_ms=0, wh=0., ah=0.,
                           peak_c=first.temperature_c, samples=1, reason="recording")
        self.previous = first
        self.last = now

    def stop(self, reason):
        if self.active:
            self.active["reason"] = reason
            self.history.appendleft(self.active)
            self.active = None

    def tick(self, model, now):
        row = self.active
        if not row:
            return
        delta = now - self.last
        if model.active_fault != Fault.NONE:
            self.stop("fault")
        elif model.output_state != OutputState.ON:
            self.stop("output_off")
        elif delta < 0 or delta > 2000:
            self.stop("gap")
        elif delta >= 100:
            try:
                sample = model.sample()
            except SimulatorError:
                self.stop("fault")
                return
            if (sample.fault != Fault.NONE or sample.output != OutputState.ON
                    or sample.sample_id <= self.previous.sample_id
                    or not all(math.isfinite(v) for v in
                               (sample.current_a, sample.power_w, sample.temperature_c))):
                self.stop("fault")
                return
            hours = delta / 3600000
            row["elapsed_ms"] += delta
            row["wh"] += (sample.power_w + self.previous.power_w) * hours / 2
            row["ah"] += (sample.current_a + self.previous.current_a) * hours / 2
            row["peak_c"] = max(row["peak_c"], sample.temperature_c)
            row["samples"] += 1
            self.previous, self.last = sample, now

    def snapshot(self):
        return {"active": dict(self.active) if self.active else None,
                "history": list(self.history), "physical_charging": False}
