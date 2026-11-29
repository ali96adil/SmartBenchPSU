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
