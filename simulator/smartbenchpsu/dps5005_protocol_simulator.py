"""Software-only Modbus endpoint using the provisional DPS5005 profile.

This is an explicit synthetic peer for protocol tests. It never opens UART,
USB, Wi-Fi or another hardware transport and does not model exact DPS5005
firmware behavior. Register semantics follow the provisional profile only.
"""

from __future__ import annotations

from .model import Fault, Mode, OutputState, Simulator, SimulatorError
from .modbus import ProtocolError, append_crc, verify_frame
from .reference_profile import STATUS_REGISTER_COUNT


class Dps5005ProtocolSimulator:
    """Handle synthetic FC03/06/16 requests against an idealized supply model."""

    def __init__(self, simulator: Simulator | None = None, address: int = 1,
                 firmware_raw: int = 17, input_voltage_raw: int = 1200) -> None:
        if not isinstance(address, int) or isinstance(address, bool) or not 1 <= address <= 247:
            raise ValueError("address out of range")
        for name, value in (("firmware_raw", firmware_raw), ("input_voltage_raw", input_voltage_raw)):
            if not isinstance(value, int) or isinstance(value, bool) or not 0 <= value <= 0xFFFF:
                raise ValueError(f"{name} must be an unsigned 16-bit integer")
        self.simulator = simulator or Simulator()
        self.address = address
        self.firmware_raw = firmware_raw
        self.input_voltage_raw = input_voltage_raw
        self.key_locked_raw = 0
        self.backlight_raw = 3

    def process_request(self, frame: bytes) -> bytes | None:
        """Return a response, or None for timeout/disconnect/wrong slave.

        A bad request CRC raises ProtocolError because this is a host-side
        protocol fixture, not a byte-stream transport that can observe noise.
        Injected response faults are applied after request CRC/address checks.
        """
        payload = verify_frame(frame)
        if payload[0] != self.address:
            return None
        fault = self.simulator.active_fault
        if fault in (Fault.TIMEOUT, Fault.DISCONNECT):
            return None
        if fault == Fault.RESTART:
            # A restarted endpoint remains output-off until explicit enable.
            pass
        function = payload[1]
        if function == 0x03:
            response = self._read_registers(payload)
        elif function == 0x06:
            response = self._write_single(payload)
        elif function == 0x10:
            response = self._write_multiple(payload)
        else:
            response = self._exception(function, 0x01)

        if fault == Fault.CRC_ERROR and response is not None:
            return response[:-1] + bytes((response[-1] ^ 0x01,))
        if fault == Fault.MALFORMED and response is not None:
            return response[:-2]
        return response

    def _read_registers(self, payload: bytes) -> bytes:
        if len(payload) != 6:
            return self._exception(0x03, 0x03)
        start = (payload[2] << 8) | payload[3]
        count = (payload[4] << 8) | payload[5]
        if not 1 <= count <= STATUS_REGISTER_COUNT:
            return self._exception(0x03, 0x03)
        if start + count > STATUS_REGISTER_COUNT:
            return self._exception(0x03, 0x02)
        try:
            words = self._status_registers()
        except SimulatorError:
            return self._exception(0x03, 0x04)
        selected = words[start:start + count]
        response = bytearray((self.address, 0x03, 2 * count))
        for word in selected:
            response.extend((word >> 8, word & 0xFF))
        return append_crc(bytes(response))

    def _write_single(self, payload: bytes) -> bytes:
        if len(payload) != 6:
            return self._exception(0x06, 0x03)
        register = (payload[2] << 8) | payload[3]
        value = (payload[4] << 8) | payload[5]
        try:
            self._apply_write(register, value)
        except KeyError:
            return self._exception(0x06, 0x02)
        except ValueError:
            return self._exception(0x06, 0x03)
        except SimulatorError:
            return self._exception(0x06, 0x04)
        return append_crc(payload)

    def _write_multiple(self, payload: bytes) -> bytes:
        if len(payload) < 7:
            return self._exception(0x10, 0x03)
        start = (payload[2] << 8) | payload[3]
        count = (payload[4] << 8) | payload[5]
        byte_count = payload[6]
        if not 1 <= count <= 123 or byte_count != count * 2 or len(payload) != 7 + byte_count:
            return self._exception(0x10, 0x03)
        if start != 0 or count != 2:
            return self._exception(0x10, 0x02)
        voltage_raw = (payload[7] << 8) | payload[8]
        current_raw = (payload[9] << 8) | payload[10]
        try:
            self.simulator.setpoints(voltage_raw / 100.0, current_raw / 1000.0)
        except ValueError:
            return self._exception(0x10, 0x03)
        except SimulatorError:
            return self._exception(0x10, 0x04)
        ack = bytes((self.address, 0x10, payload[2], payload[3], payload[4], payload[5]))
        return append_crc(ack)

    def _apply_write(self, register: int, value: int) -> None:
        if register == 0:
            current = self.simulator.sample().requested_current_a
            self.simulator.setpoints(value / 100.0, current)
        elif register == 1:
            voltage = self.simulator.sample().requested_voltage_v
            self.simulator.setpoints(voltage, value / 1000.0)
        elif register == 9:
            if value == 0:
                self.simulator.output_off()
            elif value == 1:
                self.simulator.output_on()
            else:
                raise ValueError("output state must be zero or one")
        elif register == 6:
            if value not in (0, 1):
                raise ValueError("lock state must be zero or one")
            self.key_locked_raw = value
        else:
            raise KeyError(register)

    def _status_registers(self) -> tuple[int, ...]:
        sample = self.simulator.sample()
        power_raw = round(sample.power_w * 100)
        # POWER scaling is unresolved on hardware. The *simulator convention*
        # is hundredths of a watt and must never be mistaken for device evidence.
        protection_raw = {
            Fault.NONE: 0,
            Fault.RESTART: 0,
            Fault.OVER_VOLTAGE: 1,
            Fault.OVER_CURRENT: 2,
        }.get(sample.fault, 0xFFFF)
        mode_raw = {Mode.CV: 0, Mode.CC: 1}.get(sample.mode, 0)
        output_raw = 1 if sample.output == OutputState.ON else 0
        return (
            round(sample.requested_voltage_v * 100),
            round(sample.requested_current_a * 1000),
            round(sample.voltage_v * 100),
            round(sample.current_a * 1000),
            power_raw,
            self.input_voltage_raw,
            self.key_locked_raw,
            protection_raw,
            mode_raw,
            output_raw,
            self.backlight_raw,
            5005,
            self.firmware_raw,
        )

    def _exception(self, function: int, code: int) -> bytes:
        return append_crc(bytes((self.address, function | 0x80, code)))
