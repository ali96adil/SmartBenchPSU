import json
import unittest
from integrations.bench_check import check, read, PATHS


class StationChecks(unittest.TestCase):
    def test_station(self):
        common = dict(schema=1, source="development", network="station", physical_output=None, control_locked=True)
        status = dict(common, simulation_only=False, telemetry=None, boot_image="valid", settings="loaded")
        info = dict(common, mqtt="publishing", ota_install=False, independent_cutoff=None,
                    reverse_current_protection=None, dps_readback=None)
        def fixture(host,path):
            return [json.dumps(status),json.dumps(info),"SmartBenchPSU,Development,UNKNOWN,1\n",
                    "UNAVAILABLE\n"][PATHS.index(path)]
        result=check("test",fixture)
        self.assertIsNone(result["physical_output"])
        self.assertFalse(result["charging_approved"] or result["flash_approved"])
        for target, key, value in ((status,"network","private_ap"),(info,"control_locked",False),
                                   (info,"physical_output",False),(status,"simulation_only",True),
                                   (info,"mqtt","arbitrary"),(info,"ota_install",True)):
            prior=target[key]
            target[key]=value
            with self.assertRaises(ValueError):
                check("test",fixture)
            target[key]=prior

    def test_no_other_targets(self):
        for host,path in (("127.0.0.1","preflight"),("example.org","diagnostics"),
                          ("192.168.1.20","output"),("8.8.8.8","diagnostics")):
            with self.assertRaises(ValueError):
                read(host,path)
