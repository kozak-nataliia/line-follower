// Prints the 5 line-sensor outputs (OUT1..OUT5) every 200 ms.
// Wiring: sensor power from 3V3, see docs/wiring.md.
constexpr int SENSOR_PINS[5] = {36, 39, 34, 35, 32};  // OUT1..OUT5

void setup() {
  Serial.begin(115200);
  for (int pin : SENSOR_PINS) pinMode(pin, INPUT);
}

void loop() {
  for (int pin : SENSOR_PINS) {
    Serial.print(digitalRead(pin));
    Serial.print(' ');
  }
  Serial.println();
  delay(200);
}
