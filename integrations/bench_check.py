"""Read-only station checks. Explicit private IPv4 only, no discovery or writes."""
import argparse
import http.client
import ipaddress
import json

PATHS = ("diagnostics", "preflight", "scpi?cmd=*IDN%3F", "scpi?cmd=SYST%3ASTAT%3F")
LAN = tuple(map(ipaddress.ip_network, ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16")))


def read(host, path):
    if path not in PATHS or not any(ipaddress.IPv4Address(host) in net for net in LAN):
        raise ValueError("private station address required")
    conn = http.client.HTTPConnection(host, 80, timeout=3)
    try:
        conn.request("GET", "/api/v1/" + path, headers={"Cache-Control":"no-cache"})
        response = conn.getresponse()
        data = response.read(2049)
        if response.status != 200 or len(data)>2048:
            raise ValueError("unavailable")
        return data.decode("ascii")
    finally:
        conn.close()


def check(host, fetch=read):
    status, preflight, identity, readback = [fetch(host, path) for path in PATHS]
    a, b = json.loads(status), json.loads(preflight)
    if any(not isinstance(v, dict) or v.get("source")!="development" or
           type(v.get("schema")) is not int or v["schema"]!=1 or
           v.get("network")!="station" or v.get("control_locked") is not True or
           v.get("physical_output", False) is not None for v in (a,b)):
        raise ValueError("unrecognized station")
    if (a.get("simulation_only") is not False or a.get("telemetry",False) is not None
            or b.get("ota_install") is not False or
            any(b.get(k, False) is not None for k in
                ("independent_cutoff", "reverse_current_protection", "dps_readback"))
            or identity!="SmartBenchPSU,Development,UNKNOWN,1\n" or readback!="UNAVAILABLE\n"):
        raise ValueError("unexpected capability")
    phases = ("disabled","offline","waiting_clock","connecting","publishing","retry","profile_missing_or_invalid")
    if (b.get("mqtt") not in phases or a.get("settings") not in
            ("default","loaded","rejected","storage_error","unknown") or
            a.get("boot_image") not in ("factory","pending","valid","unknown")):
        raise ValueError("unknown status")
    return {"diagnostics":"locked", "scpi":"identity_only", "mqtt":b["mqtt"],
            "boot_image":a["boot_image"], "settings":a["settings"], "physical_output":None,
            "charging_approved":False, "flash_approved":False}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("station")
    try:
        result=check(parser.parse_args().station)
    except (OSError, ValueError, http.client.HTTPException, RecursionError):
        parser.error("لم يكتمل التحقق من هوية واجهة التشخيص وحالة القفل")
    print(json.dumps(result,indent=2))
    print("الفحص للقراءة فقط. حالة الخرج الفعلي مجهولة.")
    return 0 if (result["mqtt"]=="publishing" and result["boot_image"] in ("valid","factory")
                 and result["settings"] in ("loaded","default")) else 1


if __name__=="__main__":
    raise SystemExit(main())
