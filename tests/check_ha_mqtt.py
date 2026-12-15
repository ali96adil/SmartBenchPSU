"""Run only against the throwaway loopback broker in test_mqtt_broker.sh."""
import json
import os
from pathlib import Path
import multiprocessing
import threading
import time
import paho.mqtt.client as mqtt
from integrations.home_bridge import Bridge, run
from simulator.smartbenchpsu import Simulator
from simulator.smartbenchpsu.server import create_server

if __name__ == "__main__":
    model = Simulator()
    model.setpoints(5, 1)
    server = create_server(0, model)
    threading.Thread(target=server.serve_forever,daemon=True).start()
    b = Bridge(port=server.server_port,allow_timer=True)
    peer = mqtt.Client(client_id="ha_test")
    history = []
    peer.on_message = lambda c,u,msg: history.append((msg.topic,msg.payload))
    peer.connect("127.0.0.1",28883)
    peer.subscribe("#",qos=1)
    worker = multiprocessing.get_context("spawn").Process(target=run,args=(b,"127.0.0.1",28883,None,True))
    def wait(topic, payload=None):
        end = time.monotonic()+6
        while time.monotonic() < end:
            peer.loop(timeout=0.1)
            for index,(key,data) in enumerate(history):
                if topic == key and (payload is None or data == payload):
                    history.pop(index)
                    return data
        raise AssertionError(topic)
    if os.getenv("SB_PACKETS"):
        for topic, payload, retain in json.loads(Path(os.environ["SB_PACKETS"]).read_text()):
            peer.publish(topic, payload, qos=1, retain=bool(int(retain)))
            wait(topic, payload.encode())
        print("Direct device packet replay passed through Mosquitto")
    worker.start()
    try:
        for item in b.discover():
            assert json.loads(wait(item["topic"]))["expire_after"] == 10
        wait(b.base+"/availability",b"online")
        initial = json.loads(wait(b.base+"/telemetry"))
        assert initial["session_status"] == "idle" and initial["session_wh"] is None
        token = initial["run_token"]
        msg = json.dumps(dict(token=token,seconds=2))
        peer.publish(b.base+"/timer",msg,1)
        wait(b.base+"/result",b"accepted")
        assert model.output_state.value == "ON"
        peer.publish(b.base+"/timer",msg,1)
        wait(b.base+"/result",b"rejected")
        history.clear()
        worker.terminate()
        worker.join(3)
        wait(b.base+"/availability",b"offline")
        time.sleep(2.2)
        assert model.output_state.value == "OFF"
        print("HA discovery, timer, replay rejection, last will and autonomous OFF passed")
    finally:
        worker.terminate()
        worker.join(3)
        peer.disconnect()
        server.shutdown()
        server.server_close()
