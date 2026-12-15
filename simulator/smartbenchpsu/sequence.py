"""Deterministic software-only programmable output sequence engine."""

from __future__ import annotations

from dataclasses import dataclass
from enum import Enum
import math

from .model import OutputState, Simulator, SimulatorError


MAX_SEQUENCE_STEPS = 128
MAX_SEQUENCE_DURATION_MS = 3_600_000


class SequenceStatus(str, Enum):
    IDLE = "IDLE"
    RUNNING = "RUNNING"
    PAUSED = "PAUSED"
    COMPLETE = "COMPLETE"
    STOPPED = "STOPPED"
    FAULT = "FAULT"


@dataclass(frozen=True)
class SequenceStep:
    voltage_v: float
    current_a: float
    duration_ms: int


class SequenceRunner:
    """Runs bounded setpoint steps against a Simulator with injected time."""

    def __init__(self, simulator: Simulator) -> None:
        self._simulator = simulator
        self._steps: tuple[SequenceStep, ...] = ()
        self._status = SequenceStatus.IDLE
        self._index = 0
        self._started_at = 0
        self._last_now = 0
        self._paused_elapsed = 0

    def start(self, steps: list[dict[str, object]], now_ms: int) -> dict[str, object]:
        if self._status in (SequenceStatus.RUNNING, SequenceStatus.PAUSED):
            raise ValueError("stop the active sequence before starting another")
        if not isinstance(now_ms, int) or isinstance(now_ms, bool) or now_ms < self._last_now:
            raise ValueError("sequence time must be a monotonic integer millisecond value")
        parsed = self._validate(steps)
        if self._simulator.output_state == OutputState.TRIPPED:
            raise SimulatorError("clear the latched fault before starting a sequence")
        self._steps = parsed
        self._index = 0
        self._started_at = now_ms
        self._last_now = now_ms
        self._paused_elapsed = 0
        try:
            first = self._steps[0]
            self._simulator.setpoints(first.voltage_v, first.current_a)
            self._simulator.output_on()
        except (ValueError, SimulatorError) as exc:
            self._simulator.output_off()
            self._status = SequenceStatus.FAULT
            raise SimulatorError(f"sequence could not start safely: {exc}") from exc
        self._status = SequenceStatus.RUNNING
        return self.snapshot(now_ms)

    def advance(self, now_ms: int) -> dict[str, object]:
        self._check_time(now_ms)
        if self._status != SequenceStatus.RUNNING:
            return self.snapshot(now_ms)
        if self._simulator.output_state != OutputState.ON:
            self._status = SequenceStatus.FAULT
            self._simulator.output_off()
            return self.snapshot(now_ms)
        elapsed = now_ms - self._started_at
        total = sum(step.duration_ms for step in self._steps)
        if elapsed >= total:
            self._simulator.output_off()
            self._status = SequenceStatus.COMPLETE
            self._index = len(self._steps)
            return self.snapshot(now_ms)

        boundary = 0
        next_index = 0
        for index, step in enumerate(self._steps):
            boundary += step.duration_ms
            if elapsed < boundary:
                next_index = index
                break
        if next_index != self._index:
            try:
                step = self._steps[next_index]
                self._simulator.setpoints(step.voltage_v, step.current_a)
            except (ValueError, SimulatorError):
                self._simulator.output_off()
                self._status = SequenceStatus.FAULT
            else:
                self._index = next_index
        return self.snapshot(now_ms)

    def pause(self, now_ms: int) -> dict[str, object]:
        state = self.advance(now_ms)
        if self._status == SequenceStatus.RUNNING:
            self._paused_elapsed = now_ms - self._started_at
            self._simulator.output_off()
            self._status = SequenceStatus.PAUSED
        return self.snapshot(now_ms)

    def resume(self, now_ms: int) -> dict[str, object]:
        self._check_time(now_ms)
        if self._status != SequenceStatus.PAUSED:
            raise ValueError("no paused sequence to resume")
        if self._simulator.output_state == OutputState.TRIPPED:
            self._status = SequenceStatus.FAULT
            raise SimulatorError("cannot resume after a latched simulator fault")
        step = self._steps[self._index]
        try:
            self._simulator.setpoints(step.voltage_v, step.current_a)
            self._simulator.output_on()
        except (ValueError, SimulatorError) as exc:
            self._status = SequenceStatus.FAULT
            self._simulator.output_off()
            raise SimulatorError(f"sequence could not resume safely: {exc}") from exc
        self._started_at = now_ms - self._paused_elapsed
        self._last_now = now_ms
        self._status = SequenceStatus.RUNNING
        return self.snapshot(now_ms)

    def stop(self) -> dict[str, object]:
        self._simulator.output_off()
        if self._status not in (SequenceStatus.IDLE, SequenceStatus.COMPLETE, SequenceStatus.FAULT):
            self._status = SequenceStatus.STOPPED
        return self.snapshot(self._last_now)

    def snapshot(self, now_ms: int) -> dict[str, object]:
        elapsed = 0
        if self._steps:
            if self._status == SequenceStatus.PAUSED:
                elapsed = self._paused_elapsed
            elif self._status in (SequenceStatus.RUNNING, SequenceStatus.COMPLETE):
                elapsed = min(max(0, now_ms - self._started_at), sum(s.duration_ms for s in self._steps))
        current = self._steps[self._index] if self._index < len(self._steps) else None
        return {
            "status": self._status.value,
            "step_index": self._index,
            "step_count": len(self._steps),
            "elapsed_ms": elapsed,
            "total_duration_ms": sum(step.duration_ms for step in self._steps),
            "current_step": None if current is None else {
                "voltage_v": current.voltage_v,
                "current_a": current.current_a,
                "duration_ms": current.duration_ms,
            },
            "output": self._simulator.output_state.value,
        }

    def _check_time(self, now_ms: int) -> None:
        if not isinstance(now_ms, int) or isinstance(now_ms, bool) or now_ms < self._last_now:
            raise ValueError("sequence time must be a monotonic integer millisecond value")
        self._last_now = now_ms

    def _validate(self, steps: list[dict[str, object]]) -> tuple[SequenceStep, ...]:
        if not isinstance(steps, list) or not 1 <= len(steps) <= MAX_SEQUENCE_STEPS:
            raise ValueError(f"sequence must contain 1 to {MAX_SEQUENCE_STEPS} steps")
        parsed: list[SequenceStep] = []
        total = 0
        for row in steps:
            if not isinstance(row, dict):
                raise ValueError("each sequence step must be an object")
            try:
                if any(type(row[field]) not in (int, float) for field in ("voltage_v", "current_a")):
                    raise ValueError("numeric setpoints required")
                voltage = float(row["voltage_v"])
                current = float(row["current_a"])
                duration = row["duration_ms"]
            except (KeyError, TypeError, ValueError, OverflowError) as exc:
                raise ValueError("each step requires voltage_v, current_a, and duration_ms") from exc
            limits = self._simulator.limits
            if (not math.isfinite(voltage) or not math.isfinite(current) or voltage <= 0 or current <= 0 or
                    voltage > limits.max_voltage_v or current > limits.max_current_a or
                    voltage * current > limits.max_power_w):
                raise ValueError("step setpoint exceeds simulator safety limits")
            if not isinstance(duration, int) or isinstance(duration, bool) or duration <= 0:
                raise ValueError("step duration must be a positive integer number of milliseconds")
            total += duration
            if total > MAX_SEQUENCE_DURATION_MS:
                raise ValueError("total sequence duration exceeds one hour")
            parsed.append(SequenceStep(voltage, current, duration))
        return tuple(parsed)
