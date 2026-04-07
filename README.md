# WiFi-3D-Fusion

Real-time human presence detection and 3D visualization using ESP32 CSI (Channel State Information).

This project captures Wi-Fi signal data from an ESP32-S3 board, infers human position using a machine learning model, and visualizes the results on a beautiful dark-mode 3D web dashboard.

## 🚀 Setting Up on a New Laptop

To run this project on a new laptop, follow these steps sequentially:

### 1. Requirements

Ensure you have **Python 3.9+** installed on your MacBook.

### 2. Download the Model

The project requires the pre-trained PyTorch model for inference. 
1. Download `wifi3d_model_ts.pt`.
2. Place the file anywhere in your home directory or directly inside this project folder. The launch script will automatically find it.

### 3. Running the Project

The easiest way to run the project is using the automated launch script. This script automatically sets up a virtual environment, installs dependencies, finds the model, and starts the server.

1. Open your terminal in the project directory.
2. Run the launcher script:
```bash
bash ./run_wifi3d.sh
```
3. If it's your first time, you may want to manually create the environment if the script doesn't do it for you automatically:
```bash
python3 -m venv venv
source venv/bin/activate
pip install torch numpy pyyaml loguru flask scapy Flask-Cors waitress
bash ./run_wifi3d.sh
```

4. The dashboard will automatically open at `http://localhost:5001/`.

## 📡 ESP32 Board Setup

To stream data to your computer, you need to configure your ESP32-S3:

1. Flash your ESP32-S3 with the CSI extraction firmware using the ESP-IDF.
2. Configure the ESP32 to connect to the same Wi-Fi network as your laptop.
3. Configure the ESP32 firmware to stream UDP packets to:
   - **Destination IP:** Your laptop's local IP address (e.g., `192.168.1.X`).
   - **Destination Port:** `5566`
4. Once the ESP32 is powered on and streaming, the dashboard tag will change from `offline` to `live` (ESP32 Connected).

## Troubleshooting

- **Crash on Start:** Make sure you aren't missing any dependencies. Run the manual installation commands listed in Step 3.
- **Dashboard says "Dummy":** The system isn't receiving packets from the ESP32. Verify that your Mac's firewall isn't blocking UDP port 5566, and double-check your laptop's IP address matches what's configured on the ESP32.
