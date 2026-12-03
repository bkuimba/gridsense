// GridSense - House B (control house)
// Metering + outage reporting + ESP-NOW telemetry. No switchable load.
//
// Pins:  INA219 SDA=GPIO21, SCL=GPIO22 (address 0x40)
//        GPIO27 = ZESA input, INPUT_PULLUP (wire to GND = grid available)
//        Load: VIN -> INA219 Vin+ -> Vin- -> 220R -> red LED -> GND (always on)

#include <Wire.h>
#include <WiFi.h>
#include <esp_now.h>
#include <Adafruit_INA219.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

const char HOUSE_ID = 'B';
const int GRID_PIN = 27;
const unsigned long SEND_INTERVAL_MS = 2000;

typedef struct __attribute__((packed)) {
  char house; uint8_t grid; uint8_t nonEssentialOn;
  float voltage_V; float current_mA; float power_mW; uint32_t seq;
} Telemetry;

uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
Adafruit_INA219 ina219;
bool lastGrid = true;
uint32_t seq = 0;
unsigned long lastSend = 0;

bool gridAvailable() { return digitalRead(GRID_PIN) == LOW; }

void sendTelemetry(bool grid) {
  Telemetry t;
  t.house = HOUSE_ID;
  t.grid = grid;
  t.nonEssentialOn = 0;           // House B has no switchable load
  t.voltage_V  = ina219.getBusVoltage_V();
  t.current_mA = ina219.getCurrent_mA();
  t.power_mW   = ina219.getPower_mW();
  t.seq = ++seq;
  esp_err_t r = esp_now_send(broadcastAddr, (uint8_t *)&t, sizeof(t));
  Serial.printf("[%s] V: %.2f V | I: %.1f mA | P: %.1f mW | sent #%lu %s\n",
                grid ? "GRID" : "OUTAGE", t.voltage_V, t.current_mA, t.power_mW,
                (unsigned long)t.seq, r == ESP_OK ? "ok" : "FAILED");
}

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  pinMode(GRID_PIN, INPUT_PULLUP);
  Serial.begin(115200);
  Wire.begin(21, 22);
  delay(1000);
  if (!ina219.begin()) { Serial.println("INA219 not found"); while (true) delay(10); }

  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  if (esp_now_init() != ESP_OK) { Serial.println("ESP-NOW init failed"); while (true) delay(10); }
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcastAddr, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  lastGrid = gridAvailable();
  Serial.println("GridSense House B running (ESP-NOW)");
}

void loop() {
  bool grid = gridAvailable();
  if (grid != lastGrid) {
    delay(50);
    grid = gridAvailable();
    if (grid != lastGrid) {
      lastGrid = grid;
      Serial.println(grid ? ">>> ZESA RESTORED" : ">>> ZESA OUTAGE");
      sendTelemetry(grid);
      lastSend = millis();
    }
  }
  if (millis() - lastSend >= SEND_INTERVAL_MS) {
    lastSend = millis();
    sendTelemetry(grid);
  }
}
