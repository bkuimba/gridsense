// GridSense - House A (smart house)
// Metering + outage detection + load shedding + ESP-NOW telemetry
//
// Pins:  INA219 SDA=GPIO21, SCL=GPIO22 (address 0x40)
//        GPIO19 -> 220R -> Q1 base (essential, green LED)
//        GPIO25 -> 220R -> Q2 base (non-essential, yellow LED)
//        GPIO27  = ZESA input, INPUT_PULLUP (wire to GND = grid available)

#include <Wire.h>
#include <WiFi.h>
#include <esp_now.h>
#include <Adafruit_INA219.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

const char HOUSE_ID = 'A';
const int ESSENTIAL_PIN     = 19;  // green LED via Q1
const int NON_ESSENTIAL_PIN = 25;  // yellow LED via Q2
const int GRID_PIN          = 27;  // ZESA input: wire to GND = grid present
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

void applyLoadPolicy(bool grid) {
  digitalWrite(ESSENTIAL_PIN, HIGH);                    // essential always on
  digitalWrite(NON_ESSENTIAL_PIN, grid ? HIGH : LOW);   // shed during outage
}

void sendTelemetry(bool grid) {
  Telemetry t;
  t.house = HOUSE_ID;
  t.grid = grid;
  t.nonEssentialOn = grid;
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
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);   // radio start-up dip must not reset the board
  pinMode(ESSENTIAL_PIN, OUTPUT);
  pinMode(NON_ESSENTIAL_PIN, OUTPUT);
  pinMode(GRID_PIN, INPUT_PULLUP);

  Serial.begin(115200);
  Wire.begin(21, 22);
  delay(1000);
  if (!ina219.begin()) { Serial.println("INA219 not found"); while (true) delay(10); }

  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);          // smaller current bursts
  if (esp_now_init() != ESP_OK) { Serial.println("ESP-NOW init failed"); while (true) delay(10); }
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcastAddr, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  lastGrid = gridAvailable();
  applyLoadPolicy(lastGrid);
  Serial.println("GridSense House A running (ESP-NOW)");
}

void loop() {
  bool grid = gridAvailable();
  if (grid != lastGrid) {
    delay(50);                                  // ignore wire bounce
    grid = gridAvailable();
    if (grid != lastGrid) {
      lastGrid = grid;
      applyLoadPolicy(grid);
      Serial.println(grid ? ">>> ZESA RESTORED - all loads on"
                          : ">>> ZESA OUTAGE - non-essential load shed");
      delay(100);                               // let the current settle
      sendTelemetry(grid);                      // report the change immediately
      lastSend = millis();
    }
  }
  if (millis() - lastSend >= SEND_INTERVAL_MS) {
    lastSend = millis();
    sendTelemetry(grid);
  }
}
