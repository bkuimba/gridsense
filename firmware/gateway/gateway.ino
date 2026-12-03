// GridSense - Gateway
// Receives ESP-NOW telemetry from House A and House B and prints it over USB serial
// (115200 baud). The dashboard (dashboard/index.html) reads these lines.
// Blue LED: solid = booting | quick flash = radio started | slow blink = running

#include <WiFi.h>
#include <esp_now.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

const int LED = 2;

typedef struct __attribute__((packed)) {
  char     house;          // 'A' or 'B'
  uint8_t  grid;           // 1 = ZESA available, 0 = outage
  uint8_t  nonEssentialOn; // House A only
  float    voltage_V;
  float    current_mA;
  float    power_mW;
  uint32_t seq;            // packet counter
} Telemetry;

Telemetry lastA, lastB;
volatile bool newA = false, newB = false;
volatile unsigned long seenA = 0, seenB = 0;
bool onlineA = false, onlineB = false;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

#if ESP_ARDUINO_VERSION_MAJOR >= 3
void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
#else
void onReceive(const uint8_t *mac, const uint8_t *data, int len) {
#endif
  if (len != sizeof(Telemetry)) return;
  Telemetry t;
  memcpy(&t, data, sizeof(t));
  portENTER_CRITICAL(&mux);
  if (t.house == 'A') { lastA = t; newA = true; seenA = millis(); }
  if (t.house == 'B') { lastB = t; newB = true; seenB = millis(); }
  portEXIT_CRITICAL(&mux);
}

void printHouse(const Telemetry &t) {
  Serial.printf("[House %c] ZESA: %-9s", t.house, t.grid ? "AVAILABLE" : "OUTAGE");
  if (t.house == 'A') Serial.printf(" | Non-essential: %-4s", t.nonEssentialOn ? "ON" : "SHED");
  else                Serial.print ("                      ");
  Serial.printf(" | %.2f V | %5.1f mA | %6.1f mW | packet #%lu\n",
                t.voltage_V, t.current_mA, t.power_mW, (unsigned long)t.seq);
}

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  pinMode(LED, OUTPUT);
  digitalWrite(LED, HIGH);
  Serial.begin(115200);
  delay(2000);
  Serial.println("Gateway booting... starting radio");

  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  for (int i = 0; i < 6; i++) { digitalWrite(LED, i % 2); delay(100); }

  if (esp_now_init() != ESP_OK) { Serial.println("ESP-NOW init failed"); while (true) delay(1000); }
  esp_now_register_recv_cb(onReceive);
  Serial.println("GridSense Gateway ready - waiting for houses...");
  Serial.print("Gateway MAC: "); Serial.println(WiFi.macAddress());
}

void loop() {
  static unsigned long lastBlink = 0;
  if (millis() - lastBlink >= 1000) {
    lastBlink = millis();
    digitalWrite(LED, !digitalRead(LED));
  }

  Telemetry a, b; bool gotA = false, gotB = false;
  portENTER_CRITICAL(&mux);
  if (newA) { a = lastA; newA = false; gotA = true; }
  if (newB) { b = lastB; newB = false; gotB = true; }
  unsigned long sa = seenA, sb = seenB;
  portEXIT_CRITICAL(&mux);

  if (gotA) { if (!onlineA) { Serial.println(">>> House A ONLINE"); onlineA = true; } printHouse(a); }
  if (gotB) { if (!onlineB) { Serial.println(">>> House B ONLINE"); onlineB = true; } printHouse(b); }

  unsigned long now = millis();
  if (onlineA && now - sa > 6000) { Serial.println(">>> House A OFFLINE (no data for 6 s)"); onlineA = false; }
  if (onlineB && now - sb > 6000) { Serial.println(">>> House B OFFLINE (no data for 6 s)"); onlineB = false; }
  delay(20);
}
