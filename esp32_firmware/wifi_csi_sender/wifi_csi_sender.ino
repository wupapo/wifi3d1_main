/*
 * WiFi-3D-Fusion — ESP32-S3-DevKitC-1 Firmware
 * ================================================
 * Board: ESP32-S3-DevKitC-1 (16MB Flash, 8MB RAM)
 *
 * What this does:
 *   1. Connects to your WiFi (phone hotspot or home WiFi)
 *   2. Collects CSI (Channel State Information) from WiFi signals
 *   3. Sends CSI data as JSON via UDP to your MacBook
 *   4. Your MacBook runs the AI model and shows the 3D visualization
 *
 * ⚠️ IMPORTANT: Edit the 3 lines marked with "<-- EDIT THIS"
 */

#include <WiFi.h>
#include <WiFiUdp.h>
#include <ArduinoJson.h>
#include "esp_wifi.h"

// ════════════════════════════════════════════════
// ⚙️  CONFIGURATION — EDIT THESE 3 LINES
// ════════════════════════════════════════════════

const char* WIFI_SSID     = "SK_WiFIGIGACF99_2.4G";   // <-- EDIT THIS
const char* WIFI_PASSWORD = "GCU01@1476";             // <-- EDIT THIS
const char* MACBOOK_IP    = "192.168.45.85";          // <-- EDIT THIS (your MacBook IP)

// ════════════════════════════════════════════════
// 🔧  FIXED SETTINGS (don't change these)
// ════════════════════════════════════════════════

const int UDP_PORT       = 5566;   // Must match WiFi-3D-Fusion config
const int SEND_INTERVAL  = 50;     // ms between packets (20 Hz)
const int CSI_BUFFER_LEN = 128;    // CSI subcarrier count to send

WiFiUDP udp;
StaticJsonDocument<2048> jsonDoc;

// CSI callback storage
volatile bool csi_ready = false;
int8_t  csi_buf[128];
uint8_t csi_len = 0;
int     rssi_val = 0;
uint8_t channel_val = 0;

// ════════════════════════════════════════════════
// 📡 CSI CALLBACK (called by ESP32 WiFi driver)
// ════════════════════════════════════════════════

void csi_callback(void* ctx, wifi_csi_info_t* data) {
    if (!data || !data->buf) return;

    // Copy CSI amplitude data
    int copy_len = min((int)data->len, CSI_BUFFER_LEN);
    memcpy((void*)csi_buf, data->buf, copy_len);
    csi_len   = copy_len;
    rssi_val  = data->rx_ctrl.rssi;
    channel_val = data->rx_ctrl.channel;
    csi_ready = true;
}

// ════════════════════════════════════════════════
// 🚀 SETUP
// ════════════════════════════════════════════════

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n╔══════════════════════════════════════╗");
    Serial.println("║  WiFi-3D-Fusion ESP32-S3 Firmware   ║");
    Serial.println("╚══════════════════════════════════════╝");
    Serial.printf("Board: ESP32-S3-DevKitC-1 | Flash: 16MB | RAM: 8MB\n\n");

    // ── Connect to WiFi ──
    Serial.printf("📶 Connecting to WiFi: %s\n", WIFI_SSID);
    
    // Fix: Force clear old WiFi state (crucial when switching routers)
    WiFi.disconnect(true, true);
    delay(1000);
    
    // Set to Station Mode (Client) and start connection
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
        if (++attempts > 40) {
            Serial.println("\n❌ WiFi connection failed! Check SSID/password.");
            Serial.println("   Restarting in 5 seconds...");
            delay(5000);
            ESP.restart();
        }
    }

    Serial.println("\n✅ WiFi Connected!");
    Serial.printf("   IP Address:  %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("   Channel:     %d\n", WiFi.channel());
    Serial.printf("   RSSI:        %d dBm\n", WiFi.RSSI());
    Serial.printf("   Sending to:  %s:%d\n\n", MACBOOK_IP, UDP_PORT);

    // ── Enable CSI collection ──
    wifi_csi_config_t csi_config = {
        .lltf_en           = true,
        .htltf_en          = true,
        .stbc_htltf2_en    = true,
        .ltf_merge_en      = true,
        .channel_filter_en = true,
        .manu_scale        = false,
        .shift             = 15
    };

    esp_wifi_set_csi_config(&csi_config);
    esp_wifi_set_csi_rx_cb(csi_callback, NULL);
    esp_wifi_set_csi(true);

    // ── Start UDP ──
    udp.begin(UDP_PORT);

    Serial.println("📡 CSI collection started — sending data to MacBook...");
    Serial.println("   Open browser on MacBook: http://localhost:5000\n");
}

// ════════════════════════════════════════════════
// 🔄 MAIN LOOP
// ════════════════════════════════════════════════

unsigned long last_send = 0;
unsigned long packet_count = 0;

void loop() {
    unsigned long now = millis();

    if (csi_ready && (now - last_send >= SEND_INTERVAL)) {
        csi_ready = false;
        last_send = now;

        // ── Build JSON packet ──
        jsonDoc.clear();
        jsonDoc["ts"]      = now;
        jsonDoc["rssi"]    = rssi_val;
        jsonDoc["ch"]      = channel_val;
        jsonDoc["pkt"]     = ++packet_count;

        // CSI amplitudes array
        JsonArray amp = jsonDoc.createNestedArray("amp");
        for (int i = 0; i < csi_len; i++) {
            amp.add(csi_buf[i]);
        }

        // Serial.printf every 100 packets
        if (packet_count % 100 == 0) {
            Serial.printf("📦 Packets sent: %lu | RSSI: %d dBm | CSI length: %d\n",
                          packet_count, rssi_val, csi_len);
        }

        // ── Send via UDP ──
        String json_str;
        serializeJson(jsonDoc, json_str);

        udp.beginPacket(MACBOOK_IP, UDP_PORT);
        udp.print(json_str);
        udp.endPacket();
    }

    // Keep WiFi alive
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("⚠️  WiFi lost! Reconnecting...");
        WiFi.reconnect();
        delay(2000);
    }

    delay(1);
}
