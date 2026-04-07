# 🚀 WiFi-3D-Fusion Quick Run Guide

This guide covers the complete end-to-end setup for the ESP32-S3-DevKitC-1 hardware and the MacBook running the visualization server, including the pre-trained `wifi3d_model_ts.pt` model.

> **Note on Bug Fixes:** I have already patched a critical bug in `src/csi_sources/esp32_udp.py` that was previously causing all ESP32 traffic to be silently ignored because the firmware's JSON format lacked a `type` key. The project is now fully functional and tested!

---

## 📡 1. Network & Hardware Setup

**Hardware Required:** 
- ESP32-S3-DevKitC-1 (N16R8 - 16MB Flash, 8MB PSRAM)
- MacBook for running the visualization server
- Mobile Hotspot or Router

### Step 1: Same Network Connection
1. Turn on your **Mobile Hotspot** (or use a dedicated Wi-Fi router).
2. Connect your **MacBook** to this Hotspot.
3. Find your MacBook's IP address on this network by running:
   ```bash
   ./esp32_firmware/find_my_ip.sh
   ```

### Step 2: Ensure ESP32 Firmware Matches
Since the ESP32 already has `wifi_csi_sender.ino` installed, you must ensure that the Wi-Fi credentials and IP address in the code match your *current* hotspot setup.
If they do not match, open `./esp32_firmware/wifi_csi_sender/wifi_csi_sender.ino` in Arduino IDE and update:
```cpp
const char* WIFI_SSID     = "Your_Hotspot_Name";   // <-- EDIT THIS
const char* WIFI_PASSWORD = "Your_Hotspot_Password";   // <-- EDIT THIS
const char* MACBOOK_IP    = "192.168.x.x";         // <-- EDIT THIS (output from Step 1)
```
Then, flash the ESP32 again. Once running, the ESP32 will continuously send CSI packets to port `5566` on your MacBook.

---

## 💻 2. Running the AI & Visualization Server

Your system has a perfectly working Anaconda environment (`wifi3d`) that already contains Python 3.10 and PyTorch. We will use it to ensure everything runs smoothly.

### Quick Start Command
Open a terminal in this project directory (`/Users/simon/Downloads/wifi3d-main`) and run:

```bash
# 1. Activate the fully configured Python environment
source /opt/anaconda3/envs/wifi3d/bin/activate

# 2. Launch the project using the ESP32 source
./run_wifi3d.sh
```

**What this does:**
- Activates the correct Python environment.
- Automatically locates your `wifi3d_model_ts.pt` model.
- Opens an HTTP server and binds to port `5001`.
- Listens on UDP port `5566` for ESP32 CSI data.

### Step 3: View the Dashboard
1. Open your browser and go to: **[http://localhost:5001](http://localhost:5001)**
2. The dashboard should say `ESP32 Connected (Live)` if packets are arriving from the ESP32.
3. Walk around the room, and the real-time presence detection and 3D skeleton will render!

---

## 🛠 3. Troubleshooting

### Problem: Dashboard says "Dummy" or "Offline" (No data from ESP32)
* **Cause 1:** The ESP32 is not connected to the hotspot. 
  * **Fix:** Check the Arduino Serial Monitor for the ESP32 to verify it connected to your Wi-Fi successfully.
* **Cause 2:** The MacBook's IP address changed.
  * **Fix:** Re-run `find_my_ip.sh` and update the `MACBOOK_IP` in the `.ino` firmware file, then re-flash.
* **Cause 3:** Mac Firewall blocking UDP packets.
  * **Fix:** Go to macOS Settings -> Network -> Firewall -> Options, and ensure Python/run_js_visualizer.py is allowed to receive incoming connections on UDP `5566`.

### Problem: "Address already in use" Error on Startup
* **Cause:** A previous instance of the server crashed or was left running in the background.
* **Fix:** Run this command to kill old background processes:
  ```bash
  pkill -f run_js_visualizer.py
  ```

### Problem: Error loading PyTorch or Model
* **Fix:** Ensure you are using the correct Python environment. The standard Mac Python 3.13 is too new for standard PyTorch. Run:
  ```bash
  source /opt/anaconda3/envs/wifi3d/bin/activate
  ```
  Check that the model file `wifi3d_model_ts.pt` is inside the `wifi3d-main` folder. The launch script will automatically discover it.
