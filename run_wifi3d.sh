#!/bin/bash
# WiFi-3D-Fusion quick launcher for ESP32 + macOS
set -e
cd "$(dirname "$0")"

# Activate venv if present
# [ -d venv ]  && source venv/bin/activate
# [ -d .venv ] && source .venv/bin/activate

# Auto-find model
MODEL=$(find ~ -name "wifi3d_model_ts.pt" 2>/dev/null | head -1)
[ -z "$MODEL" ] && echo "⚠️  wifi3d_model_ts.pt not found — run without model" || echo "🧠 Model: $MODEL"

mkdir -p env/visualization/js env/visualization/css

pkill -f run_js_visualizer.py 2>/dev/null || true; sleep 0.5

PYTHON_BIN="python3"
if [ -f "/opt/anaconda3/envs/wifi3d/bin/python3" ]; then
    PYTHON_BIN="/opt/anaconda3/envs/wifi3d/bin/python3"
    echo "🐍 Using stable Conda environment instead of local venv to avoid PyTorch build issues."
fi

echo "🚀 Starting WiFi-3D-Fusion on http://localhost:5001/"
$PYTHON_BIN run_js_visualizer.py \
  --source esp32 \
  --port 5001 \
  ${MODEL:+--model "$MODEL"} \
  "$@"
