// GridSense test: find the INA219 on the I2C bus.
// Pass: "Found device at 0x40" repeating.

#include <Wire.h>

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);         // SDA = GPIO21, SCL = GPIO22
  delay(1000);
  Serial.println("GridSense I2C scanner starting...");
}

void loop() {
  int found = 0;
  for (byte address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      Serial.print("Found device at 0x");
      Serial.println(address, HEX);
      found++;
    }
  }
  if (found == 0) Serial.println("No I2C devices found - check wiring");
  Serial.println("-----");
  delay(3000);
}
