#!/bin/bash
# Run this on your MacBook to find your IP address
# Then put that IP into the Arduino sketch as MACBOOK_IP

echo "📍 Your MacBook IP addresses:"
echo ""
echo "── WiFi (en0) ──"
ipconfig getifaddr en0

echo ""
echo "── iPhone Hotspot (if connected) ──"
ipconfig getifaddr en0 2>/dev/null || echo "(not connected via hotspot)"

echo ""
echo "── All interfaces ──"
ifconfig | grep "inet " | grep -v 127.0.0.1

echo ""
echo "👆 Copy the IP that matches your hotspot/WiFi network"
echo "   and paste it into MACBOOK_IP in the Arduino sketch"
