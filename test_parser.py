#!/usr/bin/env python3
"""Quick test to verify the ESP32 UDP parser handles the firmware format."""
import sys, os, json
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from src.csi_sources.esp32_udp import _parse_esp32_json

# 1. Test firmware format: {"ts":..., "rssi":..., "ch":..., "pkt":..., "amp":[...]}
firmware_pkt = json.dumps({
    "ts": 12345, "rssi": -45, "ch": 6, "pkt": 1,
    "amp": list(range(128))
}).encode()
r1 = _parse_esp32_json(firmware_pkt)
if r1 is not None:
    print(f"✅ Firmware format OK — parsed {len(r1)} subcarriers")
else:
    print("❌ Firmware format FAILED — returned None")
    sys.exit(1)

# 2. Test old CSI-Tool format
old_pkt = json.dumps({"type": "CSI_DATA", "csi": list(range(64))}).encode()
r2 = _parse_esp32_json(old_pkt)
if r2 is not None:
    print(f"✅ Legacy format OK — parsed {len(r2)} subcarriers")
else:
    print("❌ Legacy format FAILED")
    sys.exit(1)

# 3. Test garbage input
r3 = _parse_esp32_json(b"not json at all")
if r3 is None:
    print("✅ Garbage input correctly rejected")
else:
    print("❌ Garbage input was not rejected!")
    sys.exit(1)

print("\n🎉 All parser tests passed!")
