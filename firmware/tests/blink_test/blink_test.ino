// GridSense test: confirm an ESP32 runs code and talks to the laptop.
// Pass: blue LED blinks, Serial Monitor (115200) prints "GridSense node alive".

void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);        // GPIO2 = on-board blue LED
}

void loop() {
  digitalWrite(2, HIGH);
  Serial.println("GridSense node alive");
  delay(500);
  digitalWrite(2, LOW);
  delay(500);
}
