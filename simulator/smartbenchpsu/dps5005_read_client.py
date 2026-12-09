"""Read-only host client for the provisional DPS5005 reference profile.

The client accepts an injected frame-exchange transport and never opens a
serial port. It is suitable for synthetic protocol tests only until the exact
DPS5005 V1.4 map, pinout, isolation and timing are physically qualified.
"""

from __future__ import annotations

from dataclasses import dataclass
import math
import time
from typing import Protocol

from .modbus import ProtocolError
from .reference_profile import (
    Dps5005ReferenceTelemetry,
    ReferenceProfileError,
    build_status_request,
    decode_status_response,
)


class FrameExchange(Protocol):
    """Transport contract. Implementations are supplied by the caller."""

    def exchange(self, request: bytes, timeout_s: float) -> bytes | None:
        """Return one response frame or None when the caller times out."""
        ...


class ReadOnlyClientError(RuntimeError):
    """Base error for a failed read-only operation."""


class ReadOnlyTimeout(ReadOnlyClientError):
    """No response arrived within the caller-specified timeout."""


class ReadOnlyProtocolFailure(ReadOnlyClientError):
    """Every response attempt failed Modbus/profile validation."""


@dataclass(frozen=True)
class ReadStatusResult:
    telemetry: Dps5005ReferenceTelemetry
    attempts: int
    received_monotonic_s: float


class Dps5005ReadOnlyClient:
    """Read DPS status with bounded, caller-configured retries.

    Only FC03 reads are constructed. Timeout is mandatory because the exact
    unit response latency has not been measured. Retries repeat an idempotent
    read only; no setpoint, output, preset, calibration or firmware write API
    exists in this client.
    """

    MAX_ATTEMPTS = 5

    def __init__(self, transport: FrameExchange, *, timeout_s: float,
                 address: int = 1, max_attempts: int = 1) -> None:
        if not callable(getattr(transport, "exchange", None)):
            raise TypeError("transport must provide exchange(request, timeout_s)")
        if isinstance(timeout_s, bool) or not isinstance(timeout_s, (int, float)):
            raise ValueError("timeout_s must be a finite positive number")
        try:
            normalized_timeout = float(timeout_s)
        except (OverflowError, ValueError) as exc:
            raise ValueError("timeout_s must be a finite positive number") from exc
        if not math.isfinite(normalized_timeout) or normalized_timeout <= 0:
            raise ValueError("timeout_s must be a finite positive number")
        if (not isinstance(max_attempts, int) or isinstance(max_attempts, bool)
                or not 1 <= max_attempts <= self.MAX_ATTEMPTS):
            raise ValueError(f"max_attempts must be between 1 and {self.MAX_ATTEMPTS}")
        if (not isinstance(address, int) or isinstance(address, bool)
                or not 1 <= address <= 247):
            raise ValueError("address out of range")
        self._transport = transport
        self._timeout_s = normalized_timeout
        self._address = address
        self._max_attempts = max_attempts

    def read_status(self) -> ReadStatusResult:
        request = build_status_request(self._address)
        last_protocol_error: ProtocolError | None = None
        last_transport_error: Exception | None = None
        for attempt in range(1, self._max_attempts + 1):
            try:
                response = self._transport.exchange(request, self._timeout_s)
            except TimeoutError as exc:
                last_transport_error = exc
                continue
            except OSError as exc:
                last_transport_error = exc
                continue
            if response is None:
                last_transport_error = TimeoutError("transport returned no response")
                continue
            if not isinstance(response, bytes):
                last_protocol_error = ProtocolError("transport response must be bytes")
                continue
            try:
                telemetry = decode_status_response(response, self._address)
            except ReferenceProfileError:
                # An unexpected model is persistent identity evidence, not a
                # transient frame error. Do not apply DPS5005 scaling to it.
                raise
            except ProtocolError as exc:
                last_protocol_error = exc
                continue
            return ReadStatusResult(telemetry, attempt, time.monotonic())

        if last_protocol_error is not None:
            raise ReadOnlyProtocolFailure(
                f"status read failed after {self._max_attempts} attempts: {last_protocol_error}"
            ) from last_protocol_error
        raise ReadOnlyTimeout(
            f"status read timed out after {self._max_attempts} attempts"
        ) from last_transport_error
