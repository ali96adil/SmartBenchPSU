import unittest

from simulator.smartbenchpsu import Fault, Mode, OutputState, SafetyLimits, Simulator, crc16_modbus
from simulator.smartbenchpsu.modbus import (
    ProtocolError,
    append_crc,
    decode_read_holding_registers,
    make_read_holding_registers,
    make_write_multiple_registers,
    make_write_single_register,
    verify_frame,
    verify_write_multiple_registers_response,
    verify_write_single_register_response,
)
from simulator.smartbenchpsu.model import SimulatorError
from simulator.smartbenchpsu.scpi import ScpiError, execute
from simulator.smartbenchpsu.mqtt_discovery import build_discovery
from simulator.smartbenchpsu.sequence import SequenceRunner, SequenceStatus
from simulator.smartbenchpsu.dps5005_protocol_simulator import Dps5005ProtocolSimulator
from simulator.smartbenchpsu.dps5005_read_client import (
    Dps5005ReadOnlyClient,
    ReadOnlyProtocolFailure,
    ReadOnlyTimeout,
)
from simulator.smartbenchpsu.reference_profile import (
    Dps5005ReferenceTelemetry,
    ProtectionStatus,
    ReferenceProfileError,
    RegulationMode,
    build_setpoints_frame,
    build_status_request,
    decode_status_registers,
    decode_status_response,
)


class ModbusTests(unittest.TestCase):
    def test_standard_crc_vector_and_wire_order(self):
        self.assertEqual(crc16_modbus(b"123456789"), 0x4B37)

    def test_read_request_crc_round_trip(self):
        frame = make_read_holding_registers(1, 0, 2)
        self.assertEqual(verify_frame(frame), bytes.fromhex("01 03 00 00 00 02"))

    def test_bad_crc_rejected(self):
        with self.assertRaises(ProtocolError):
            verify_frame(bytes.fromhex("01 03 00 00 00 02 00 00"))

    def test_invalid_parameters_rejected(self):
        for args in ((0, 0, 1), (1, 0, 0), (248, 0, 1), (1, 0, 126), (1, -1, 1)):
            with self.subTest(args=args), self.assertRaises(ValueError):
                make_read_holding_registers(*args)

    def test_read_response_decodes_values_without_assigning_semantics(self):
        response = append_crc(bytes.fromhex("01 03 04 12 34 AB CD"))
        self.assertEqual(decode_read_holding_registers(response, 1, 2), (0x1234, 0xABCD))

    def test_response_address_length_function_and_device_exception_are_checked(self):
        with self.assertRaises(ProtocolError):
            decode_read_holding_registers(append_crc(bytes.fromhex("02 03 02 00 01")), 1, 1)
        with self.assertRaises(ProtocolError):
            decode_read_holding_registers(append_crc(bytes.fromhex("01 03 04 00 01")), 1, 1)
        with self.assertRaises(ProtocolError):
            decode_read_holding_registers(append_crc(bytes.fromhex("01 04 02 00 01")), 1, 1)
        with self.assertRaises(ProtocolError):
            decode_read_holding_registers(append_crc(bytes.fromhex("01 83 02")), 1, 1)

    def test_dps5005_documented_frames_match_v12_examples(self):
        self.assertEqual(
            make_read_holding_registers(1, 2, 2),
            bytes.fromhex("01 03 00 02 00 02 65 CB"),
        )
        read_response = append_crc(bytes.fromhex("01 03 04 01 F4 13 88"))
        self.assertEqual(read_response, bytes.fromhex("01 03 04 01 F4 13 88 B7 6B"))
        self.assertEqual(decode_read_holding_registers(read_response, 1, 2), (500, 5000))
        self.assertEqual(
            make_write_single_register(1, 0, 0x0960),
            bytes.fromhex("01 06 00 00 09 60 8F B2"),
        )
        verify_write_single_register_response(
            bytes.fromhex("01 06 00 00 09 60 8F B2"), 1, 0, 0x0960
        )
        self.assertEqual(
            make_write_multiple_registers(1, 0, (0x0960, 0x05DC)),
            bytes.fromhex("01 10 00 00 00 02 04 09 60 05 DC F2 E4"),
        )
        verify_write_multiple_registers_response(
            bytes.fromhex("01 10 00 00 00 02 41 C8"), 1, 0, 2
        )

    def test_write_builders_reject_invalid_addresses_ranges_and_words(self):
        for args in ((0, 0, 1), (248, 0, 1), (1, -1, 1),
                     (1, 0x10000, 1), (1, 0, True)):
            with self.subTest(args=args), self.assertRaises(ValueError):
                make_write_single_register(*args)
        for args in ((0, 0, (1,)), (1, -1, (1,)), (1, 0xFFFF, (1, 2)),
                     (1, 0, ()), (1, 0, (True,)), (1, 0, tuple(range(124)))):
            with self.subTest(args=args), self.assertRaises(ValueError):
                make_write_multiple_registers(*args)

    def test_write_acknowledgements_must_match_the_request(self):
        with self.assertRaises(ProtocolError):
            verify_write_single_register_response(
                append_crc(bytes.fromhex("01 06 00 00 09 61")), 1, 0, 0x0960
            )
        with self.assertRaises(ProtocolError):
            verify_write_multiple_registers_response(
                append_crc(bytes.fromhex("01 10 00 00 00 01")), 1, 0, 2
            )


class Dps5005ReferenceProfileTests(unittest.TestCase):
    def setUp(self):
        self.registers = [2400, 1500, 500, 1250, 9999, 1200, 0, 0, 0, 0, 3, 5005, 17]

    def test_read_only_request_covers_documented_status_block(self):
        frame = build_status_request()
        self.assertEqual(verify_frame(frame), bytes.fromhex("01 03 00 00 00 0D"))

    def test_setpoint_builder_is_provisional_bytes_only_and_uses_fc16(self):
        self.assertEqual(
            build_setpoints_frame("24.00", "1.500"),
            make_write_multiple_registers(1, 0, (2400, 1500)),
        )

    def test_decode_keeps_reported_power_raw_and_calculates_power_separately(self):
        result = decode_status_registers(self.registers)
        self.assertIsInstance(result, Dps5005ReferenceTelemetry)
        self.assertEqual(result.model_code, 5005)
        self.assertEqual(result.firmware_raw, 17)
        self.assertEqual(result.firmware_version, 1.7)
        self.assertEqual(result.set_voltage_v, 24.0)
        self.assertEqual(result.set_current_a, 1.5)
        self.assertEqual(result.output_voltage_v, 5.0)
        self.assertEqual(result.output_current_a, 1.25)
        self.assertEqual(result.reported_power_raw, 9999)
        self.assertEqual(result.derived_power_w, 6.25)
        self.assertEqual(result.protection, ProtectionStatus.NORMAL)
        self.assertEqual(result.mode, RegulationMode.CV)
        self.assertFalse(result.key_locked)
        self.assertFalse(result.output_enabled)

    def test_status_frame_decoder_rejects_bad_crc_and_unexpected_model(self):
        response = append_crc(bytes([1, 3, 26] + [byte for word in self.registers for byte in (word >> 8, word & 0xFF)]))
        self.assertEqual(decode_status_response(response), decode_status_registers(self.registers))
        corrupt = response[:-1] + bytes([response[-1] ^ 0x80])
        with self.assertRaises(ProtocolError):
            decode_status_response(corrupt)
        wrong_model = list(self.registers)
        wrong_model[11] = 5205
        with self.assertRaises(ReferenceProfileError):
            decode_status_registers(wrong_model)

    def test_unknown_status_enums_and_non_boolean_flags_remain_unknown(self):
        registers = list(self.registers)
        registers[6], registers[7], registers[8], registers[9] = 2, 9, 9, 2
        result = decode_status_registers(registers)
        self.assertIsNone(result.key_locked)
        self.assertIsNone(result.output_enabled)
        self.assertEqual(result.protection, ProtectionStatus.UNKNOWN)
        self.assertEqual(result.mode, RegulationMode.UNKNOWN)

    def test_lock_flag_maps_only_documented_zero_and_one_values(self):
        registers = list(self.registers)
        registers[6] = 1
        self.assertTrue(decode_status_registers(registers).key_locked)

    def test_setpoint_builder_rejects_nonfinite_precision_and_out_of_range_values(self):
        for voltage, current in ((50.01, 1), (5, 5.001), (1.001, 1), (5, 1.0001), (float("nan"), 1), (5, True)):
            with self.subTest(voltage=voltage, current=current), self.assertRaises(ValueError):
                build_setpoints_frame(voltage, current)

    def test_register_shape_and_word_types_are_strict(self):
        with self.assertRaises(ReferenceProfileError):
            decode_status_registers(self.registers[:12])
        invalid = list(self.registers)
        invalid[2] = True
        with self.assertRaises(ReferenceProfileError):
            decode_status_registers(invalid)


class Dps5005ProtocolSimulatorTests(unittest.TestCase):
    def setUp(self):
        self.model = Simulator()
        self.peer = Dps5005ProtocolSimulator(self.model)

    def test_protocol_status_read_round_trips_through_reference_profile(self):
        self.model.setpoints(12.5, 1.25)
        self.model.set_load(10)
        self.model.output_on()
        request = make_read_holding_registers(1, 0, 13)
        response = self.peer.process_request(request)
        decoded = decode_status_response(response)
        self.assertEqual(decoded.model_code, 5005)
        self.assertEqual(decoded.set_voltage_v, 12.5)
        self.assertEqual(decoded.set_current_a, 1.25)
        self.assertEqual(decoded.output_voltage_v, 12.5)
        self.assertEqual(decoded.output_current_a, 1.25)
        self.assertTrue(decoded.output_enabled)

    def test_simulated_setpoint_write_and_output_control_are_explicit(self):
        request = build_setpoints_frame(9, 1)
        ack = self.peer.process_request(request)
        verify_write_multiple_registers_response(ack, 1, 0, 2)
        self.assertEqual(self.model.sample().requested_voltage_v, 9)
        self.assertEqual(self.model.sample().requested_current_a, 1)
        self.peer.process_request(make_write_single_register(1, 0, 800))
        self.peer.process_request(make_write_single_register(1, 1, 500))
        self.assertEqual(self.model.sample().requested_voltage_v, 8)
        self.assertEqual(self.model.sample().requested_current_a, 0.5)
        output_on = make_write_single_register(1, 9, 1)
        verify_write_single_register_response(self.peer.process_request(output_on), 1, 9, 1)
        self.assertEqual(self.model.output_state, OutputState.ON)
        output_off = make_write_single_register(1, 9, 0)
        verify_write_single_register_response(self.peer.process_request(output_off), 1, 9, 0)
        self.assertEqual(self.model.output_state, OutputState.OFF)

    def test_protocol_response_faults_cover_timeout_disconnect_crc_and_malformed(self):
        request = make_read_holding_registers(1, 0, 13)
        for fault in (Fault.TIMEOUT, Fault.DISCONNECT):
            self.model.inject(fault)
            self.assertIsNone(self.peer.process_request(request))
            self.model.clear_fault()
        self.model.inject(Fault.CRC_ERROR)
        with self.assertRaises(ProtocolError):
            decode_status_response(self.peer.process_request(request))
        self.model.clear_fault()
        self.model.inject(Fault.MALFORMED)
        with self.assertRaises(ProtocolError):
            decode_status_response(self.peer.process_request(request))

    def test_address_mismatch_is_silent_and_bad_request_crc_is_rejected(self):
        self.assertIsNone(self.peer.process_request(make_read_holding_registers(2, 0, 13)))
        request = make_read_holding_registers(1, 0, 13)
        with self.assertRaises(ProtocolError):
            self.peer.process_request(request[:-1] + bytes([request[-1] ^ 1]))

    def test_protection_register_reports_synthetic_overcurrent_trip(self):
        self.model.inject(Fault.OVER_CURRENT)
        decoded = decode_status_response(self.peer.process_request(make_read_holding_registers(1, 0, 13)))
        self.assertEqual(decoded.protection, ProtectionStatus.OVER_CURRENT)
        self.assertFalse(decoded.output_enabled)

    def test_unsupported_functions_return_valid_modbus_exception(self):
        request = append_crc(bytes.fromhex("01 04 00 00 00 01"))
        response = self.peer.process_request(request)
        self.assertEqual(verify_frame(response), bytes.fromhex("01 84 01"))

    def test_latched_fault_rejects_simulated_enable_write(self):
        self.model.setpoints(5, 1)
        self.model.inject(Fault.OVER_VOLTAGE)
        response = self.peer.process_request(make_write_single_register(1, 9, 1))
        self.assertEqual(verify_frame(response), bytes.fromhex("01 86 04"))
        self.assertEqual(self.model.output_state, OutputState.TRIPPED)

    def test_stale_register_read_repeats_sample_and_keeps_output_disabled(self):
        self.model.setpoints(5, 1)
        self.model.set_load(10)
        self.model.output_on()
        request = make_read_holding_registers(1, 0, 13)
        first = decode_status_response(self.peer.process_request(request))
        self.model.set_load(5)
        self.model.inject(Fault.STALE_DATA)
        stale = decode_status_response(self.peer.process_request(request))
        self.assertEqual(stale.output_voltage_v, first.output_voltage_v)
        self.assertEqual(stale.output_current_a, first.output_current_a)
        self.assertFalse(stale.output_enabled)
        self.assertEqual(stale.protection, ProtectionStatus.UNKNOWN)

    def test_restart_does_not_auto_enable_and_unsupported_register_write_is_rejected(self):
        self.model.setpoints(5, 1)
        self.model.output_on()
        self.model.restart()
        status = decode_status_response(self.peer.process_request(make_read_holding_registers(1, 0, 13)))
        self.assertFalse(status.output_enabled)
        response = self.peer.process_request(make_write_single_register(1, 10, 4))
        self.assertEqual(verify_frame(response), bytes.fromhex("01 86 02"))
        enable = make_write_single_register(1, 9, 1)
        verify_write_single_register_response(self.peer.process_request(enable), 1, 9, 1)
        self.assertEqual(self.model.output_state, OutputState.ON)

class QueueFrameTransport:
    def __init__(self, *responses):
        self.responses = list(responses)
        self.requests = []
        self.timeouts = []

    def exchange(self, request, timeout_s):
        self.requests.append(request)
        self.timeouts.append(timeout_s)
        response = self.responses.pop(0)
        if isinstance(response, Exception):
            raise response
        return response


class Dps5005ReadOnlyClientTests(unittest.TestCase):
    def test_reads_status_through_injected_peer_without_enabling_output(self):
        model = Simulator()
        model.setpoints(5, 1)
        peer = Dps5005ProtocolSimulator(model)

        class PeerTransport:
            def __init__(self):
                self.requests = []

            def exchange(self, request, timeout_s):
                self.requests.append((request, timeout_s))
                return peer.process_request(request)

        transport = PeerTransport()
        result = Dps5005ReadOnlyClient(transport, timeout_s=0.25).read_status()
        self.assertEqual(result.telemetry.model_code, 5005)
        self.assertEqual(result.attempts, 1)
        self.assertGreaterEqual(result.received_monotonic_s, 0)
        self.assertEqual(verify_frame(transport.requests[0][0])[1], 0x03)
        self.assertEqual(transport.requests[0][1], 0.25)
        self.assertEqual(model.output_state, OutputState.OFF)

    def test_bounded_idempotent_read_retry_recovers_after_timeout(self):
        peer = Dps5005ProtocolSimulator()
        request = make_read_holding_registers(1, 0, 13)
        transport = QueueFrameTransport(None, peer.process_request(request))
        result = Dps5005ReadOnlyClient(transport, timeout_s=0.4, max_attempts=2).read_status()
        self.assertEqual(result.attempts, 2)
        self.assertEqual(transport.requests[0], transport.requests[1])
        self.assertEqual(transport.timeouts, [0.4, 0.4])

    def test_crc_failure_can_retry_but_exhaustion_is_reported(self):
        valid = Dps5005ProtocolSimulator().process_request(make_read_holding_registers(1, 0, 13))
        corrupt = valid[:-1] + bytes([valid[-1] ^ 1])
        recovered = Dps5005ReadOnlyClient(
            QueueFrameTransport(corrupt, valid), timeout_s=0.2, max_attempts=2
        ).read_status()
        self.assertEqual(recovered.attempts, 2)
        with self.assertRaises(ReadOnlyProtocolFailure):
            Dps5005ReadOnlyClient(
                QueueFrameTransport(corrupt, corrupt), timeout_s=0.2, max_attempts=2
            ).read_status()

    def test_timeout_exhaustion_has_separate_error(self):
        with self.assertRaises(ReadOnlyTimeout):
            Dps5005ReadOnlyClient(
                QueueFrameTransport(None, TimeoutError("late")), timeout_s=0.1, max_attempts=2
            ).read_status()

    def test_wrong_model_is_not_retried_or_decoded_as_dps5005(self):
        registers = [0] * 13
        registers[11] = 5015
        payload = bytes([1, 3, 26] + [byte for word in registers for byte in (word >> 8, word & 0xFF)])
        response = append_crc(payload)
        transport = QueueFrameTransport(response, response, response)
        with self.assertRaises(ReferenceProfileError):
            Dps5005ReadOnlyClient(transport, timeout_s=0.1, max_attempts=3).read_status()
        self.assertEqual(len(transport.requests), 1)

    def test_client_configuration_is_bounded_and_timeout_is_required(self):
        transport = QueueFrameTransport(None)
        for kwargs in (
            {},
            {"timeout_s": 0},
            {"timeout_s": float("inf")},
            {"timeout_s": 10 ** 1000},
            {"timeout_s": 0.1, "max_attempts": 6},
            {"timeout_s": 0.1, "max_attempts": True},
            {"timeout_s": 0.1, "address": 248},
        ):
            with self.subTest(kwargs=kwargs), self.assertRaises((TypeError, ValueError)):
                Dps5005ReadOnlyClient(transport, **kwargs)


class SimulatorTests(unittest.TestCase):
    def setUp(self):
        self.sim = Simulator()
        self.sim.setpoints(12, 2)

    def test_cv_and_cc_loads(self):
        self.sim.set_load(10)
        self.sim.output_on()
        cv = self.sim.sample()
        self.assertEqual(cv.mode, Mode.CV)
        self.assertAlmostEqual(cv.voltage_v, 12)
        self.sim.set_load(2)
        cc = self.sim.sample()
        self.assertEqual(cc.mode, Mode.CC)
        self.assertAlmostEqual(cc.current_a, 2)

    def test_off_and_restart_are_disabled_until_explicit_enable(self):
        self.sim.restart()
        self.assertEqual(self.sim.sample().output, OutputState.OFF)
        self.sim.output_on()
        self.assertEqual(self.sim.sample().output, OutputState.ON)

    def test_restart_does_not_restore_output_state(self):
        self.sim.restart()
        self.assertEqual(self.sim.sample().output, OutputState.OFF)

    def test_setpoint_limits_and_power_limit(self):
        with self.assertRaises(ValueError):
            self.sim.setpoints(51, 1)
        with self.assertRaises(ValueError):
            Simulator(SafetyLimits(max_power_w=24)).setpoints(12, 3)

    def test_protection_trip_latches_output_off(self):
        self.sim.output_on()
        self.sim.inject(Fault.OVER_TEMPERATURE)
        self.assertEqual(self.sim.sample().output, OutputState.TRIPPED)
        with self.assertRaises(SimulatorError):
            self.sim.output_on()
        self.sim.clear_fault()
        self.assertEqual(self.sim.sample().output, OutputState.OFF)

    def test_transport_and_corrupt_response_faults(self):
        for fault in (Fault.TIMEOUT, Fault.DISCONNECT, Fault.CRC_ERROR, Fault.MALFORMED):
            with self.subTest(fault=fault):
                self.sim.output_on()
                self.sim.inject(fault)
                self.assertEqual(self.sim.output_state, OutputState.TRIPPED)
                self.sim.output_off()
                self.assertEqual(self.sim.output_state, OutputState.TRIPPED)
                with self.assertRaises(SimulatorError):
                    self.sim.sample()
                self.sim.clear_fault()
                self.assertEqual(self.sim.output_state, OutputState.OFF)

    def test_simulator_scpi_subset_and_safe_reset(self):
        self.assertIn("SOFTWARE_ONLY", execute("*IDN?", self.sim))
        self.assertEqual(execute("VOLT 5", self.sim), "OK")
        self.assertEqual(execute("CURR 1", self.sim), "OK")
        self.assertEqual(execute("VOLT?", self.sim), "5.000000")
        self.assertEqual(execute("OUTP ON", self.sim), "OK")
        self.assertEqual(execute("OUTP?", self.sim), "1")
        self.assertEqual(execute("OUTP OFF", self.sim), "OK")
        self.assertEqual(execute("*RST", self.sim), "OK")
        self.assertEqual(execute("OUTP?", self.sim), "0")

    def test_simulator_scpi_rejects_compound_unknown_and_invalid_setpoints(self):
        for command in ("VOLT 100", "VOLT NAN", "OUTP ON;*RST", "BOGUS?"):
            with self.subTest(command=command), self.assertRaises(ScpiError):
                execute(command, self.sim)

    def test_home_assistant_discovery_payloads_are_telemetry_only(self):
        entities = build_discovery()
        self.assertEqual(len(entities), 5)
        self.assertEqual(len({item["payload"]["unique_id"] for item in entities}), 5)
        self.assertTrue(all("command_topic" not in item["payload"] for item in entities))
        self.assertTrue(all(item["payload"]["availability_topic"] == "smartbenchpsu/simulator/availability" for item in entities))

    def test_home_assistant_discovery_rejects_unsafe_topic_segments(self):
        for kwargs in ({"device_id": "../admin"}, {"base_topic": "supply/../command"}, {"discovery_prefix": "ha/#"}):
            with self.subTest(kwargs=kwargs), self.assertRaises(ValueError):
                build_discovery(**kwargs)

    def test_stale_data_is_marked_by_repeated_sample_id(self):
        current = self.sim.sample()
        self.sim.output_on()
        self.sim.inject(Fault.STALE_DATA)
        stale = self.sim.sample()
        self.assertEqual(stale.sample_id, current.sample_id)
        self.assertEqual(stale.fault, Fault.STALE_DATA)
        self.assertEqual(stale.output, OutputState.TRIPPED)


class SequenceTests(unittest.TestCase):
    def setUp(self):
        self.sim = Simulator()
        self.runner = SequenceRunner(self.sim)
        self.steps = [
            {"voltage_v": 5, "current_a": 1, "duration_ms": 100},
            {"voltage_v": 9, "current_a": 1, "duration_ms": 200},
        ]

    def test_bounded_sequence_runs_steps_and_disables_output_at_completion(self):
        self.assertEqual(self.runner.start(self.steps, 1000)["status"], "RUNNING")
        self.assertEqual(self.runner.advance(1100)["current_step"]["voltage_v"], 9)
        done = self.runner.advance(1300)
        self.assertEqual(done["status"], "COMPLETE")
        self.assertEqual(done["output"], "OFF")

    def test_pause_resume_preserves_elapsed_position_and_stop_disables_output(self):
        self.runner.start(self.steps, 1000)
        paused = self.runner.pause(1050)
        self.assertEqual(paused["status"], "PAUSED")
        self.assertEqual(paused["output"], "OFF")
        resumed = self.runner.resume(2000)
        self.assertEqual(resumed["elapsed_ms"], 50)
        self.assertEqual(resumed["output"], "ON")
        stopped = self.runner.stop()
        self.assertEqual(stopped["status"], "STOPPED")
        self.assertEqual(stopped["output"], "OFF")

    def test_invalid_bounds_time_and_latched_fault_never_start_or_resume(self):
        for steps in (
            [],
            [{"voltage_v": 51, "current_a": 1, "duration_ms": 10}],
            [{"voltage_v": 5, "current_a": 1, "duration_ms": 3_600_001}],
        ):
            with self.subTest(steps=steps), self.assertRaises(ValueError):
                self.runner.start(steps, 100)
        with self.assertRaises(ValueError):
            self.runner.start(self.steps, True)
        self.runner.start(self.steps, 100)
        with self.assertRaises(ValueError):
            self.runner.advance(99)
        self.sim.inject(Fault.DISCONNECT)
        self.assertEqual(self.runner.advance(101)["status"], "FAULT")
        self.assertEqual(self.sim.output_state, OutputState.TRIPPED)


if __name__ == "__main__":
    unittest.main()
