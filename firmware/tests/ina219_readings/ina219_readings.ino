// GridSense test: read voltage, current and power from the INA219 once a second.
// Pass: about 0 mA with no load; about 12.5 mA with one LED + 220R on a 4.9 V bus.

#include <Wire.h>
#include <Adafruit_INA219.h>

Adafruit_INA219 ina219;

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  delay(1000);
  if (!ina219.begin()) {
    Serial.println("INA219 not found - check wiring");
    while (true) delay(10);
  }
  Serial.println("GridSense INA219 ready");
}

void loop() {
  Serial.print("Voltage: ");  Serial.print(ina219.getBusVoltage_V(), 2); Serial.print(" V   |   ");
  Serial.print("Current: ");  Serial.print(ina219.getCurrent_mA(), 1);   Serial.print(" mA   |   ");
  Serial.print("Power: ");    Serial.print(ina219.getPower_mW(), 1);     Serial.println(" mW");
  delay(1000);
}
