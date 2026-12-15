import math
import unittest

from simulator.smartbenchpsu.model import Fault, Simulator, SimulatorError
from simulator.smartbenchpsu.battery_log import BatteryLog, profile

META = dict(chemistry="LiFePO4", series=4, capacity_ah=12, bms="absent")


class BatteryTests(unittest.TestCase):
    def setUp(self):
        self.model = Simulator()
        self.model.setpoints(5, 1)
        self.model.set_load(10)
        self.log = BatteryLog()

    def test_metadata_is_not_authorization(self):
        for chemistry in ("Li-ion", "LiFePO4"):
            for bms in ("unknown", "present", "absent"):
                with self.assertRaises(SimulatorError):
                    self.log.start(dict(META, chemistry=chemistry, bms=bms), self.model, 0)
        self.assertFalse(self.log.snapshot()["physical_charging"])
        self.assertEqual(self.model.output_state.value, "OFF")

    def test_reject_invalid(self):
        for extra in (dict(series=True), dict(series=0), dict(capacity_ah=math.inf),
                      dict(capacity_ah=False), dict(bms=1), dict(chemistry="other"),
                      dict(enable=True)):
            with self.assertRaises(ValueError):
                profile(dict(META, **extra))

    def test_integration(self):
        self.model.output_on()
        self.log.start(META, self.model, 0)
        with self.assertRaises(SimulatorError):
            self.log.start(META, self.model, 1)
        for i in range(1, 3601):
            self.log.tick(self.model, 1000*i)
        self.log.stop("manual")
        self.assertEqual(self.model.output_state.value, "ON")
        row = self.log.history[0]
        self.assertAlmostEqual(row["ah"], .5)
        self.assertAlmostEqual(row["wh"], 2.5)
        self.assertEqual(row["elapsed_ms"], 3600000)

    def test_gaps_and_faults(self):
        self.model.output_on()
        for i in range(25):
            self.log.start(META, self.model, 100)
            self.log.tick(self.model, 99 if i%2 else 2200)
            self.assertIsNone(self.log.active)
            self.assertEqual(self.log.history[0]["reason"], "gap")
        self.assertEqual(len(self.log.history), 20)
        self.log.start(META, self.model, 100)
        self.model.inject(Fault.STALE_DATA)
        self.log.tick(self.model, 101)
        self.assertEqual(self.log.history[0]["reason"], "fault")
        self.assertEqual(self.log.history[0]["ah"], 0)
