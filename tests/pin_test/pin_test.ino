// Static pin test (no PWM): each L298N control pin goes HIGH for 5 s, one at a time.
// Use it to check the A/B/C/D LEDs on the L298N and to measure voltages.
// Press IO0 to start. Press EN, then IO0, to run again.
constexpr int PINS[4] = {13, 27, 26, 25};  // L298N A, B, C, D
const char* NAMES[4] = {"A (GPIO13, pin 15, orange)", "B (GPIO27, pin 11, yellow)",
                        "C (GPIO26, pin 10, green)", "D (GPIO25, pin 9, blue)"};
constexpr int BUTTON = 0;

void setup() {
  Serial.begin(115200);
  for (int p : PINS) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }
  pinMode(BUTTON, INPUT_PULLUP);
  Serial.println("Press IO0 to start the pin test");
  while (digitalRead(BUTTON) == HIGH) delay(10);
  delay(1000);

  for (int i = 0; i < 4; i++) {
    Serial.print(NAMES[i]);
    Serial.println(" -> HIGH for 5 s");
    digitalWrite(PINS[i], HIGH);
    delay(5000);
    digitalWrite(PINS[i], LOW);
    delay(1000);
  }
  Serial.println("done");
}

void loop() {}
