"""Home Assistant MQTT Discovery payloads for simulator telemetry only."""

from __future__ import annotations

import re
from typing import Any


_SEGMENT = re.compile(r"^[A-Za-z0-9_-]{1,48}$")


def build_discovery(device_id: str = "simulator", base_topic: str = "smartbenchpsu/simulator",
                    discovery_prefix: str = "homeassistant") -> list[dict[str, Any]]:
    """Return discovery topics/payloads; does not connect to or publish to MQTT."""
    if not _SEGMENT.fullmatch(device_id):
        raise ValueError("device_id must use letters, digits, underscore or dash")
    if any(not _SEGMENT.fullmatch(part) for part in base_topic.split("/")):
        raise ValueError("base_topic must contain safe MQTT topic segments")
    if not _SEGMENT.fullmatch(discovery_prefix):
        raise ValueError("discovery_prefix must be one safe MQTT topic segment")

    device = {
        "identifiers": [f"smartbenchpsu_{device_id}"],
        "name": "SmartBenchPSU Simulator",
        "manufacturer": "SmartBenchPSU project",
        "model": "Software simulator",
    }
    state_topic = f"{base_topic}/telemetry"
    availability_topic = f"{base_topic}/availability"
    specifications = [
        ("voltage", "Voltage", "voltage", "V", "voltage_v", 3),
        ("current", "Current", "current", "A", "current_a", 3),
        ("power", "Power", "power", "W", "power_w", 2),
        ("temperature", "Temperature", "temperature", "°C", "temperature_c", 1),
    ]
    entities: list[dict[str, Any]] = []
    for key, name, device_class, unit, field, precision in specifications:
        payload = {
            "name": name,
            "unique_id": f"smartbenchpsu_{device_id}_{key}",
            "state_topic": state_topic,
            "value_template": (
                f"{{{{ value_json.{field} if value_json.fault | default('unknown') == 'none' "
                f"and value_json.{field} is number and value_json.{field} is not boolean "
                "else 'None' }}"
            ),
            "availability_topic": availability_topic,
            "payload_available": "online",
            "payload_not_available": "offline",
            "device": device,
            "device_class": device_class,
            "unit_of_measurement": unit,
            "state_class": "measurement",
            "suggested_display_precision": precision,
        }
        entities.append({
            "topic": f"{discovery_prefix}/sensor/smartbenchpsu_{device_id}_{key}/config",
            "payload": payload,
        })

    entities.append({
        "topic": f"{discovery_prefix}/binary_sensor/smartbenchpsu_{device_id}_output/config",
        "payload": {
            "name": "Output enabled",
            "unique_id": f"smartbenchpsu_{device_id}_output",
            "state_topic": state_topic,
            "value_template": (
                "{{ value_json.output if value_json.fault | default('unknown') == 'none' "
                "and value_json.output | default('') in ['ON', 'OFF'] else 'None' }}"
            ),
            "availability_topic": availability_topic,
            "payload_available": "online",
            "payload_not_available": "offline",
            "payload_on": "ON",
            "payload_off": "OFF",
            "device": device,
        },
    })
    return entities
