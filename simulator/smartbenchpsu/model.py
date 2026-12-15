"""Deterministic software-only supply model with fail-safe restart behavior."""

from __future__ import annotations

from dataclasses import dataclass, replace
from enum import Enum
import math


class Mode(str, Enum):
    CV = "CV"
    CC = "CC"
    OFF = "OFF"


class OutputState(str, Enum):
    OFF = "OFF"
    ON = "ON"
    TRIPPED = "TRIPPED"


class Fault(str, Enum):
    NONE = "none"
    TIMEOUT = "timeout"
    DISCONNECT = "disconnect"
    CRC_ERROR = "crc_error"
    MALFORMED = "malformed"
    STALE_DATA = "stale_data"
    OVER_TEMPERATURE = "over_temperature"
    OVER_VOLTAGE = "over_voltage"
    OVER_CURRENT = "over_current"
    RESTART = "restart"


class SimulatorError(RuntimeError):
    pass


@dataclass(frozen=True)
class SafetyLimits:
    max_voltage_v: float = 50.0
    max_current_a: float = 5.0
    max_power_w: float = 250.0
    max_temperature_c: float = 80.0

    def __post_init__(self) -> None:
        values = (self.max_voltage_v, self.max_current_a, self.max_power_w, self.max_temperature_c)
        if not all(math.isfinite(x) and x > 0 for x in values):
            raise ValueError("all safety limits must be finite and positive")


@dataclass(frozen=True)
class Telemetry:
    requested_voltage_v: float
    requested_current_a: float
    voltage_v: float
    current_a: float
    power_w: float
    mode: Mode
    output: OutputState
    temperature_c: float
    sample_id: int
    fault: Fault


class Simulator:
    """Idealized CV/CC supply model. No physical I/O is performed."""

    def __init__(self, limits: SafetyLimits | None = None) -> None:
        self.limits = limits or SafetyLimits()
        self._set_v = 0.0
        self._set_i = 0.0
        self._output = OutputState.OFF
        self._fault = Fault.NONE
        self._load_ohm = math.inf
        self._temperature = 25.0
        self._sample_id = 0
        self._last_good: Telemetry | None = None

    def setpoints(self, voltage_v: float, current_a: float) -> None:
        if self._output == OutputState.TRIPPED:
            raise SimulatorError("clear the latched fault before changing setpoints")
        if type(voltage_v) not in (int, float) or type(current_a) not in (int, float):
            raise ValueError("numeric setpoints required")
        if not math.isfinite(voltage_v) or not 0 <= voltage_v <= self.limits.max_voltage_v:
            raise ValueError("voltage exceeds configured safety bounds")
        if not math.isfinite(current_a) or not 0 <= current_a <= self.limits.max_current_a:
            raise ValueError("current exceeds configured safety bounds")
        if voltage_v * current_a > self.limits.max_power_w:
            raise ValueError("setpoint power exceeds configured safety bound")
        self._set_v, self._set_i = float(voltage_v), float(current_a)

    def set_load(self, resistance_ohm: float) -> None:
        if (type(resistance_ohm) not in (int, float) or
                not math.isfinite(resistance_ohm) or resistance_ohm <= 0):
            raise ValueError("load resistance must be positive")
        self._load_ohm = float(resistance_ohm)

    def output_on(self) -> None:
        if self._output == OutputState.TRIPPED:
            raise SimulatorError("fault is latched; clear it before enabling output")
        if self._set_v <= 0 or self._set_i <= 0:
            raise SimulatorError("positive voltage and current setpoints are required")
        self._output = OutputState.ON
        if self._fault == Fault.RESTART:
            self._fault = Fault.NONE

    def output_off(self) -> None:
        # An ordinary OFF command must not acknowledge or erase a protection trip.
        if self._output != OutputState.TRIPPED:
            self._output = OutputState.OFF

    @property
    def output_state(self) -> OutputState:
        return self._output

    @property
    def active_fault(self) -> Fault:
        return self._fault

    def restart(self) -> None:
        """Simulate MCU/device restart; output always comes up disabled."""
        self._output = OutputState.OFF
        self._fault = Fault.RESTART
        self._last_good = None

    def clear_fault(self) -> None:
        self._fault = Fault.NONE
        if self._output == OutputState.TRIPPED:
            self._output = OutputState.OFF

    def inject(self, fault: Fault) -> None:
        if fault == Fault.NONE:
            self.clear_fault()
            return
        if fault in (Fault.OVER_TEMPERATURE, Fault.OVER_VOLTAGE, Fault.OVER_CURRENT):
            self._fault = fault
            self._output = OutputState.TRIPPED
        elif fault in (Fault.TIMEOUT, Fault.DISCONNECT, Fault.CRC_ERROR, Fault.MALFORMED, Fault.STALE_DATA):
            self._fault = fault
            self._output = OutputState.TRIPPED
        elif fault == Fault.RESTART:
            self.restart()
        else:
            self._fault = fault

    def sample(self) -> Telemetry:
        if self._fault in (Fault.TIMEOUT, Fault.DISCONNECT):
            raise SimulatorError(self._fault.value)
        if self._fault == Fault.CRC_ERROR:
            raise SimulatorError("CRC error")
        if self._fault == Fault.MALFORMED:
            raise SimulatorError("malformed device response")
        if self._fault == Fault.STALE_DATA and self._last_good is not None:
            return replace(self._last_good, output=self._output, fault=Fault.STALE_DATA)
        self._sample_id += 1
        volts = amps = 0.0
        mode = Mode.OFF
        if self._output == OutputState.ON:
            open_circuit_v = min(self._set_v, self._set_i * self._load_ohm)
            amps = min(self._set_i, self._set_v / self._load_ohm)
            volts = open_circuit_v
            mode = Mode.CC if amps >= self._set_i and volts < self._set_v else Mode.CV
            if volts * amps > self.limits.max_power_w:
                self.inject(Fault.OVER_CURRENT)
                volts = amps = 0.0
                mode = Mode.OFF
        telemetry = Telemetry(
            self._set_v, self._set_i, volts, amps, volts * amps, mode,
            self._output, self._temperature, self._sample_id, self._fault,
        )
        if self._fault == Fault.STALE_DATA:
            return self._last_good or telemetry
        self._last_good = telemetry
        return telemetry
